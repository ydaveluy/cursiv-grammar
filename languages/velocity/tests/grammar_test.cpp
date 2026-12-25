#include "audit_regressions.hpp"
#include "native_followup_cases.hpp"
// The grammar itself: every file of the upstream corpus parses clean, and a
// few field values are read back out of the tree -- a converter that
// silently misreads a value passes every structural check but not this one.

#include <algorithm>
#include <array>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "velocity/CoreServices.hpp"
#include "velocity/ast.hpp"

namespace {

const velocity::ast::VariableRef* find_variable(
    const velocity::ast::Block& block, std::string_view name) {
  for (const velocity::ast::Atom& atom : block.atoms) {
    const auto* const expr = std::get_if<velocity::ast::Expr*>(&atom);
    if (expr == nullptr || *expr == nullptr) continue;
    if ((*expr)->type != &cursiv::kAstTypeTag<velocity::ast::VariableRef>)
      continue;
    const auto* const ref =
        static_cast<const velocity::ast::VariableRef*>(*expr);
    if (ref->name == name) return ref;
  }
  return nullptr;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<velocity::VelocityCoreServices,
                             velocity::VelocitySharedCoreServices,
                             velocity::install_core_module>();
  velocity_followup::run(language);

  std::vector<std::filesystem::path> paths;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.is_regular_file()) paths.push_back(entry.path());
  std::sort(paths.begin(), paths.end());
  REQUIRE(!paths.empty());

  // Kept alive for the whole run: every string_view in a parsed tree points
  // into its source text, and every AstNode* into the ParseResult's arena,
  // so both must outlive every read -- a ParseResult local to the loop body
  // would leave helloBlock/mathBlock dangling the moment it went out of
  // scope.
  std::vector<std::string> texts;
  texts.reserve(paths.size());
  std::vector<cursiv::ParseResult> results;
  results.reserve(paths.size());

  const velocity::ast::Block* helloBlock = nullptr;
  const velocity::ast::Block* mathBlock = nullptr;

  for (const std::filesystem::path& path : paths) {
    texts.push_back(cursiv::test::readFile(path.string()));
    const std::string& text = texts.back();
    REQUIRE(!text.empty());

    results.push_back(cursiv::test::expectCleanParse(*language.language.parser,
                                                     text, path.string()));
    const cursiv::ParseResult& result = results.back();

    const auto* const root = result.valueAs<velocity::ast::Block>();
    REQUIRE(root != nullptr);

    const auto& block = *root;
    if (path.filename() == "hello_world.vm") helloBlock = &block;
    if (path.filename() == "math.vm") mathBlock = &block;
  }

  REQUIRE(helloBlock != nullptr);
  const velocity::ast::VariableRef* const foo =
      find_variable(*helloBlock, "foo");
  REQUIRE(foo != nullptr);
  REQUIRE(!foo->quiet);

  // hello_world.vm's `#set( $foo = "Velocity" )`: the assigned value should
  // read back as the unquoted string, not the raw quoted text.
  bool sawSetFoo = false;
  for (const velocity::ast::Atom& atom : helloBlock->atoms) {
    const auto* const directive = std::get_if<velocity::ast::Directive*>(&atom);
    if (directive == nullptr || *directive == nullptr) continue;
    if ((*directive)->type != &cursiv::kAstTypeTag<velocity::ast::SetDirective>)
      continue;
    const auto& set =
        *static_cast<const velocity::ast::SetDirective*>(*directive);
    if (set.value == nullptr ||
        set.value->type != &cursiv::kAstTypeTag<velocity::ast::StringLit>)
      continue;
    const auto& lit = *static_cast<const velocity::ast::StringLit*>(set.value);
    CHECK(lit.value == "Velocity");
    sawSetFoo = true;
  }
  REQUIRE(sawSetFoo);

  // math.vm's `#set( $foo = $bar lt 4 )`: the word-spelled operator reads
  // back with the same meaning as its symbol, `<`.
  REQUIRE(mathBlock != nullptr);
  bool sawLt = false;
  for (const velocity::ast::Atom& atom : mathBlock->atoms) {
    const auto* const directive = std::get_if<velocity::ast::Directive*>(&atom);
    if (directive == nullptr || *directive == nullptr) continue;
    if ((*directive)->type != &cursiv::kAstTypeTag<velocity::ast::SetDirective>)
      continue;
    const auto& set =
        *static_cast<const velocity::ast::SetDirective*>(*directive);
    if (set.value == nullptr ||
        set.value->type != &cursiv::kAstTypeTag<velocity::ast::BinaryExpr>)
      continue;
    const auto& bin = *static_cast<const velocity::ast::BinaryExpr*>(set.value);
    if (bin.op == velocity::ast::Operator::lt) sawLt = true;
  }
  CHECK(sawLt);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("velocity_grammar_test");
}
