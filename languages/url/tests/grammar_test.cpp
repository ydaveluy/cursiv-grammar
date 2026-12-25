#include "audit_regressions.hpp"
#include "native_conformance.hpp"
#include "uri_component_cases.hpp"
// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check the tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "url/CoreServices.hpp"
#include "url/ast.hpp"

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<url::UrlCoreServices, url::UrlSharedCoreServices,
                             url::install_core_module>();
  uri_component_cases(language);

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".url")
        continue;
      const std::filesystem::path& file = entry.path();
      ++total;

      const std::string text = cursiv::test::readFile(file.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, file.filename().string());

      const auto* const root = result.valueAs<url::ast::Url>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  native_conformance::run();
  the_examples_parse();
  return cursiv::test::report("url_grammar_test");
}
