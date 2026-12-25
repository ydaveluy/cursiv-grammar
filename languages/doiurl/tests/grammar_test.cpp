// The smoke test of the language: build the container the way a workspace
// does, read every sample, and check the tree.

#include <string>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "doiurl/CoreServices.hpp"
#include "doiurl/ast.hpp"

namespace {

constexpr const char* kSamples[] = {
    "example1.doiurl",       "example2.doiurl",  "example3.doiurl",
    "example4.doiurl",       "example6.doiurl",  "example7.doiurl",
    "example10.doiurl",      "example12.doiurl", "multi-segment.doiurl",
    "query-fragment.doiurl",
};

void the_examples_parse() {
  const auto language = cursiv::createLanguage<doiurl::DoiurlCoreServices,
                                               doiurl::DoiurlSharedCoreServices,
                                               doiurl::install_core_module>();
  doiurl_regressions(language.language);

  for (const char* sample : kSamples) {
    const bool authored = std::string(sample) == "multi-segment.doiurl" ||
                          std::string(sample) == "query-fragment.doiurl";
    const std::string path = (authored ? std::string(CURSIV_TEST_DIR)
                                       : std::string(CURSIV_EXAMPLE_DIR)) +
                             "/" + sample;

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<doiurl::ast::DoiUri>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("doiurl_grammar_test");
}
