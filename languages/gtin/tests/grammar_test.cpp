#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "gtin/CoreServices.hpp"
#include "gtin/ast.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<gtin::GtinCoreServices,
                               gtin::GtinSharedCoreServices,
                               gtin::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "9991234567890");

    const auto* code = audit_result.valueAs<gtin::ast::Gtin>();
    REQUIRE(code);
    CHECK(code->text == "9991234567890");
    for (const auto text :
         {"4006381333931", "123456", "01234565", "1234565", "22", "12345",
          "0-42100-00526-4", "4006381333931+22", "042100005264 22",
          "400638133393112345", "042100005264   12345", "9781234123451",
          "9791234123450", "9771234123452"}) {
      const auto valid =
          cursiv::test::validationHelper(audit_language.language, text);
      const auto parsed = cursiv::test::expectCleanParse(
          *audit_language.language.parser, text, text);
      const auto* value = parsed.valueAs<gtin::ast::Gtin>();
      CHECK(valid.diagnostics.empty());

      REQUIRE(value);
      CHECK(value->text == text);
      REQUIRE(value->parent == nullptr);
      CHECK(parsed.nodes().size() == 1);
    }
    for (const auto text : {"", "123", "4006381333932", "01234566", "120003",
                            "123004", "123405", "12a34", "4006381333931+123",
                            "4006381333932 12345", "9781234123457",
                            "9791234123457", "9771234123457"}) {
      cursiv::test::expectCleanParse(*audit_language.language.parser, text,
                                     text);
      const auto invalid =
          cursiv::test::validationHelper(audit_language.language, text);

      CHECK(!invalid.diagnostics.empty());
    }
  }

  const auto language = cursiv::createLanguage<gtin::GtinCoreServices,
                                               gtin::GtinSharedCoreServices,
                                               gtin::install_core_module>();

  int total = 0;

  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    const std::filesystem::path& file = entry.path();
    ++total;

    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    const auto* const root = result.valueAs<gtin::ast::Gtin>();
    CHECK(root != nullptr && result.valueAs<gtin::ast::Gtin>()->text == text);
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("gtin_grammar_test");
}
