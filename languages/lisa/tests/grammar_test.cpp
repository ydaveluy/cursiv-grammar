// The smoke test of the language: parse every file under example/, and
// fail on a recovered parse or a wrong root type.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "lisa/CoreServices.hpp"
#include "lisa/ast.hpp"

namespace {

namespace fs = std::filesystem;

void the_examples_parse() {
  const auto language = cursiv::createLanguage<lisa::LisaCoreServices,
                                               lisa::LisaSharedCoreServices,
                                               lisa::install_core_module>();

  std::vector<fs::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : fs::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".lisa")
        files.push_back(entry.path());
  REQUIRE(!files.empty());

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<lisa::ast::Program>();
    CHECK(root != nullptr);
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "declare{int x;}program{x= - //sign\n2; "
        "x=123456789012345678901234567890; x=2=3;}");
    const auto* program = result.valueAs<lisa::ast::Program>();

    REQUIRE(program);
    REQUIRE(program->statements.size() == 3);
    const auto assignment = [&](std::size_t i) {
      const auto* stmt = cursiv::ast_cast<lisa::ast::ExpressionStatement>(
          program->statements[i]);
      return stmt ? cursiv::ast_cast<lisa::ast::AssignExpr>(stmt->expression)
                  : nullptr;
    };
    const auto* first = assignment(0);
    const auto* second = assignment(1);
    const auto* chain = assignment(2);
    const auto* signedNumber =
        first ? cursiv::ast_cast<lisa::ast::IntegerLiteral>(first->value)
              : nullptr;
    const auto* huge =
        second ? cursiv::ast_cast<lisa::ast::IntegerLiteral>(second->value)
               : nullptr;
    const auto* last = chain && chain->continuations.size() == 1
                           ? cursiv::ast_cast<lisa::ast::IntegerLiteral>(
                                 chain->continuations[0]->value)
                           : nullptr;
    REQUIRE(signedNumber);
    CHECK(signedNumber->value == "-2");
    REQUIRE(huge);
    CHECK(huge->value == "123456789012345678901234567890");
    REQUIRE(last);
    CHECK(last->value == "3");
  }
  for (const auto source : {"declare{int WHILE;}program{break;}",
                            "declare{int x;}program{x=-0;}"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("lisa_grammar_test");
}
