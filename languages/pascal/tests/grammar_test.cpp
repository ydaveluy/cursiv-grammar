// The smoke test of the language: build the container the way a workspace
// does, read every example, and check the tree.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_regressions.hpp"
#include "pascal/CoreServices.hpp"
#include "pascal/ast.hpp"

namespace {

constexpr const char* kExamples[] = {
    "helloworld.pas",  "passfail.pas", "if.pas",     "case.pas",
    "fact.pas",        "array.pas",    "array2.pas", "set.pas",
    "linkedlist2.pas", "schedule.pas",
};

// This port's own documents, exercising variant record fields, the
// `(.`/`.)` alternate brackets and empty statements, which no upstream
// example does.
constexpr const char* kOwnDocs[] = {
    "variants.pas",
    "altsyntax.pas",
    "emptystmt.pas",
};

void the_examples_parse() {
  const auto language = cursiv::createLanguage<pascal::PascalCoreServices,
                                               pascal::PascalSharedCoreServices,
                                               pascal::install_core_module>();

  const auto parses = [&](const char* dir, const char* name) {
    const std::string path = std::string(dir) + "/" + name;

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<pascal::ast::Program>();
    CHECK(root != nullptr);
  };

  for (const char* const name : kExamples) {
    parses(CURSIV_EXAMPLE_DIR, name);
  }
  for (const char* const name : kOwnDocs) {
    parses(CURSIV_TEST_DIR, name);
  }

  native_regressions::run(language.language);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("pascal_grammar_test");
}
