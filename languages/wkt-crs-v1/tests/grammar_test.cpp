#include "audit_regressions.hpp"
#include "native_regressions.hpp"
// The smoke test of the language: parse every file in example/, and check
// each tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "wktcrsv1/CoreServices.hpp"
#include "wktcrsv1/ast.hpp"

namespace {

void the_examples_parse() {
  auto language = cursiv::createLanguage<wktcrsv1::WktCrsV1CoreServices,
                                         wktcrsv1::WktCrsV1SharedCoreServices,
                                         wktcrsv1::install_core_module>();

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".wktcrsv1")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<wktcrsv1::ast::PropsFile>();
      CHECK(root != nullptr);
      const auto validation =
          cursiv::test::validationHelper(language.language, text);
      if (path.filename() == "synthetic.wktcrsv1") {
        CHECK(validation.diagnostics.size() == 2);
        for (const auto& d : validation.diagnostics)
          CHECK(d.code && d.code->isString() && d.code->string() == "wkt.axis");
      } else {
        CHECK(validation.diagnostics.empty());
      }
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  native_regressions::run();
  the_examples_parse();
  return cursiv::test::report("wktcrsv1_grammar_test");
}
