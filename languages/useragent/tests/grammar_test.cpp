#include "audit_regressions.hpp"
// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "useragent/CoreServices.hpp"
#include "useragent/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<useragent::UseragentCoreServices,
                             useragent::UseragentSharedCoreServices,
                             useragent::install_core_module>();

  int total = 0;

  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    ++total;
    const std::filesystem::path path = entry.path();

    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<useragent::ast::Document>();
    CHECK(root != nullptr);
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("useragent_grammar_test");
}
