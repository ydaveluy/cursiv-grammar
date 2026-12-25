// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check the tree.

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "telephone/CoreServices.hpp"
#include "telephone/ast.hpp"

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<telephone::TelephoneCoreServices,
                             telephone::TelephoneSharedCoreServices,
                             telephone::install_core_module>();

  int total = 0;

  // The author's accepted groups have no domestic NANP NXX constraint.
  for (const char* source : {"011 123 045 6789", "010 123 045 6789",
                             "+1+0111230456789", "+1 0101230456789"}) {
    cursiv::Document document(cursiv::TextDocument::create(
        "memory:telephone", "telephone", 0, source));
    document.language = &language.language;
    document.parseResult = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto& result = document.parseResult;
    const auto* number = result.valueAs<telephone::ast::Number>();
    REQUIRE(number);
    REQUIRE(number->variation);
    CHECK(number->variation->areaCode == "123");
    CHECK(number->variation->exchange == "045");
    CHECK(number->variation->subscriber == "6789");
    const std::string_view spelling(source);
    CHECK(number->hasCountryCode == spelling.starts_with("+1"));
    CHECK(number->hasPlus == spelling.starts_with("+1+"));
    CHECK(!number->parent);
    CHECK(number->variation->parent == number);
    CHECK(result.nodes().size() == 2);
    CHECK(result.cst().text() == spelling);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    CHECK(diagnostics.empty());
  }
  for (const char* source :
       {"4038675309", "011\t1230456789", "011123045678", "01012304567890"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK((!result.accepted || result.cst().recovered() ||
           !result.diagnostics.empty()));
  }
  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    const std::filesystem::path& file = entry.path();
    ++total;

    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    const auto* const root = result.valueAs<telephone::ast::Number>();
    CHECK(root != nullptr);
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("telephone_grammar_test");
}
