// The smoke test of the language: every document under example/ parses clean
// and builds a File at the root.

#include <filesystem>
#include <string>
#include <string_view>

#include "cmake/CoreServices.hpp"
#include "cmake/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

void bracket_arguments(const cursiv::Parser& parser) {
  struct Case {
    std::string_view input, value;
  };
  for (const Case c : {
           Case{"message([[plain]])\n", "plain"},
           Case{"message([=[${var}]=])\n", "${var}"},
           Case{"message([==[body ]=] inside]==])\n", "body ]=] inside"},
       }) {
    const auto result = cursiv::test::expectCleanParse(parser, c.input);
    const auto* file = result.valueAs<cmake::ast::File>();
    const auto* arg = file && file->commands.size() == 1 &&
                              file->commands[0]->arguments.size() == 1
                          ? cursiv::ast_cast<cmake::ast::BracketArgument>(
                                file->commands[0]->arguments[0])
                          : nullptr;

    REQUIRE(arg);
    CHECK(arg->text == c.value);
  }

  // A malformed bracket opener can still be represented as unquoted text.
  const auto result =
      cursiv::test::expectCleanParse(parser, "message([==[not closed]=])\n");
  const auto* file = result.valueAs<cmake::ast::File>();

  REQUIRE(file);
  REQUIRE(file->commands.size() == 1);
  REQUIRE(file->commands[0]->arguments.size() == 3);
  const auto* first = cursiv::ast_cast<cmake::ast::UnquotedArgument>(
      file->commands[0]->arguments[0]);
  const auto* second = cursiv::ast_cast<cmake::ast::UnquotedArgument>(
      file->commands[0]->arguments[2]);
  REQUIRE(first);
  REQUIRE(second);
  CHECK(first->text == "[");
  CHECK(second->text == "closed]=]");
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<cmake::CmakeCoreServices,
                                               cmake::CmakeSharedCoreServices,
                                               cmake::install_core_module>();
  bracket_arguments(*language.language.parser);

  int count = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".cmake")
        continue;
      ++count;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<cmake::ast::File>();
      CHECK(root != nullptr);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("cmake_grammar_test");
}
