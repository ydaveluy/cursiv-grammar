

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "rfc1960/CoreServices.hpp"
#include "rfc1960/ast.hpp"
// The smoke test of the language: build the container the way a workspace
// does, parse every sample under example/, and check each tree.

#include <string>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

template <class Language>
void checkFile(const Language& language, const char* path) {
  const std::string text = cursiv::test::readFile(path);
  CHECK(!text.empty());

  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text, path);

  const cursiv::AstNode* const root = result.value;
  REQUIRE(root != nullptr);
  CHECK(root->type->derivesFrom(&cursiv::kAstTypeTag<rfc1960::ast::Filter>));
}

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<rfc1960::Rfc1960CoreServices,
                             rfc1960::Rfc1960SharedCoreServices,
                             rfc1960::install_core_module>();
  {
    cursiv::test::expectCleanParse(*language.language.parser, "(cn=)");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "(cn=a-b)");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "(cn=Jensen\\*)");
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<rfc1960::Rfc1960CoreServices,
                             rfc1960::Rfc1960SharedCoreServices,
                             rfc1960::install_core_module>();

  for (const char* const path : {
           CURSIV_EXAMPLE_DIR "/example1.rfc1960",
           CURSIV_EXAMPLE_DIR "/example2.rfc1960",
           CURSIV_EXAMPLE_DIR "/example3.rfc1960",
           CURSIV_EXAMPLE_DIR "/example4.rfc1960",
           CURSIV_TEST_DIR "/operators.rfc1960",
       })
    checkFile(language, path);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("rfc1960_grammar_test");
}
