#include "audit_regressions.hpp"
// The smoke test of the language: parse every example, read a few field values
// back out of one document's AST.

#include <filesystem>
#include <string>
#include <vector>

#include "amber_script_cases.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "smalltalk/CoreServices.hpp"
#include "smalltalk/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<smalltalk::SmalltalkCoreServices,
                             smalltalk::SmalltalkSharedCoreServices,
                             smalltalk::install_core_module>();
  amber_script_cases::run(language);

  std::vector<std::filesystem::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".st")
        files.push_back(entry.path());
  REQUIRE(!files.empty());

  // Keep every document's text AND its ParseResult alive for the whole run:
  // the CST and AST hold string_views into the text, and the AST nodes
  // themselves live in the ParseResult's arena.
  std::vector<std::string> texts;
  texts.reserve(files.size());
  std::vector<cursiv::ParseResult> results;
  results.reserve(files.size());

  const smalltalk::ast::Sequence* sample = nullptr;
  for (const auto& path : files) {
    texts.push_back(cursiv::test::readFile(path.string()));
    const std::string& text = texts.back();
    CHECK(!text.empty());

    results.push_back(cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string()));
    const cursiv::ParseResult& result = results.back();

    const auto* const root = result.valueAs<smalltalk::ast::Sequence>();
    REQUIRE(root != nullptr);

    if (path.filename() == "temps-and-blocks.st") sample = root;
  }

  REQUIRE(sample != nullptr);

  REQUIRE(sample->temps.size() == 2);
  CHECK(sample->temps[0] == "sum");
  CHECK(sample->temps[1] == "items");
  REQUIRE(sample->statements.size() == 3);
  REQUIRE(sample->answer != nullptr);
  REQUIRE(sample->answer->type == &cursiv::kAstTypeTag<smalltalk::ast::VarRef>);
  CHECK(static_cast<const smalltalk::ast::VarRef*>(sample->answer)->name ==
        "sum");

  const cursiv::AstNode* const first = sample->statements[0];
  REQUIRE(first->type == &cursiv::kAstTypeTag<smalltalk::ast::Assignment>);
  const auto& assign = *static_cast<const smalltalk::ast::Assignment*>(first);
  CHECK(assign.name == "sum");
  REQUIRE(assign.value->type ==
          &cursiv::kAstTypeTag<smalltalk::ast::NumberLiteral>);
  CHECK(
      static_cast<const smalltalk::ast::NumberLiteral*>(assign.value)->value ==
      0.0);

  const cursiv::AstNode* const third = sample->statements[2];
  REQUIRE(third->type == &cursiv::kAstTypeTag<smalltalk::ast::MessageSend>);
  const auto& send = *static_cast<const smalltalk::ast::MessageSend*>(third);
  REQUIRE(send.selectorParts.size() == 1);
  CHECK(send.selectorParts[0] == "do:");
  REQUIRE(send.args.size() == 1);
  REQUIRE(send.args[0]->type == &cursiv::kAstTypeTag<smalltalk::ast::Block>);
  const auto& block = *static_cast<const smalltalk::ast::Block*>(send.args[0]);
  REQUIRE(block.params.size() == 1);
  CHECK(block.params[0] == "each");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("smalltalk_grammar_test");
}
