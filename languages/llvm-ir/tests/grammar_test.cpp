// The grammar end to end: every document in example/ parses clean (no
// recovery, no diagnostics), and a few real field values read back out of
// one document's AST.

#include <filesystem>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "llvmir/CoreServices.hpp"
#include "llvmir/ast.hpp"

namespace {

namespace fs = std::filesystem;
namespace ast = llvmir::ast;

}  // namespace

#include "attribute_group_cases.hpp"
#include "code_audit.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<llvmir::LlvmIrCoreServices,
                               llvmir::LlvmIrSharedCoreServices,
                               llvmir::install_core_module>();
    cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "define void @f(ptr %p) {\nentry:\n indirectbr ptr %p, [label %a, "
        "label %b, label %c]\na:\n ret void\nb:\n ret void\nc:\n ret "
        "void\n}\n");
  }

  const auto language = cursiv::createLanguage<llvmir::LlvmIrCoreServices,
                                               llvmir::LlvmIrSharedCoreServices,
                                               llvmir::install_core_module>();
  llvm_attribute_groups::run(language.language);

  int clean = 0, total = 0;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (entry.path().extension() != ".ll") continue;
    ++total;
    const std::string text = cursiv::test::readFile(entry.path().string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const auto* const root = result.valueAs<ast::Module>();
    REQUIRE(root != nullptr);
    ++clean;
  }
  REQUIRE(total != 0);
  CHECK(clean == total);

  // Read real values back: a target triple, a global's name, and a
  // function's basic blocks. Kept in its own ParseResult, alive for as long
  // as these reads need the arena it owns.
  const std::string text = cursiv::test::readFile(
      (fs::path(CURSIV_EXAMPLE_DIR) / "test.ll").string());
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto* const checked = static_cast<const ast::Module*>(result.value);

  bool sawTriple = false;
  const ast::GlobalVar* fmtstr = nullptr;
  const ast::FuncDef* mainFn = nullptr;
  for (const ast::TopLevelEntity* const entity : checked->entities) {
    if (entity->type == &cursiv::kAstTypeTag<ast::TargetDef>) {
      const auto* const td = static_cast<const ast::TargetDef*>(entity);
      if (td->kind == "triple" && !td->text.empty()) sawTriple = true;
    }
    if (entity->type == &cursiv::kAstTypeTag<ast::GlobalVar>) {
      const auto* const gv = static_cast<const ast::GlobalVar*>(entity);
      if (gv->name == "@.fmtstr") fmtstr = gv;
    }
    if (entity->type == &cursiv::kAstTypeTag<ast::FuncDef>) {
      const auto* const fn = static_cast<const ast::FuncDef*>(entity);
      if (fn->header != nullptr && fn->header->name == "@main") mainFn = fn;
    }
  }
  REQUIRE(sawTriple);
  REQUIRE(fmtstr != nullptr);
  CHECK(fmtstr->immutable == "constant");
  REQUIRE(mainFn != nullptr);
  REQUIRE(mainFn->body != nullptr);
  REQUIRE(!mainFn->body->blocks.empty());
  const ast::BasicBlock* const entryBlock = mainFn->body->blocks[0];
  CHECK(entryBlock->terminator != nullptr);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  code_audit::run();
  the_examples_parse();
  return cursiv::test::report("llvmir_grammar_test");
}
