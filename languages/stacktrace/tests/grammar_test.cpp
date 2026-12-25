#include "audit_regressions.hpp"
// The smoke test of the language: parse the example and every document
// under tests/, and check the tree each one built.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "stacktrace/CoreServices.hpp"
#include "stacktrace/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<stacktrace::StacktraceCoreServices,
                             stacktrace::StacktraceSharedCoreServices,
                             stacktrace::install_core_module>();

  static constexpr const char* kExamples[] = {
      "simple.stacktrace",
      "nested.stacktrace",
      "multi_message.stacktrace",
  };

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/checkout_failure.stacktrace";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }

  for (const char* name : kExamples) {
    const std::string path = std::string(CURSIV_TEST_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<stacktrace::ast::StackTrace>();
    REQUIRE(root != nullptr);

    const auto& trace = *root;
    CHECK(!trace.messages.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("stacktrace_grammar_test");
}
