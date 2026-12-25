// The smoke test of the language: parse every document in example/, and fail
// on any that recovers (needed a repair) or builds the wrong root type.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "xsdregex/CoreServices.hpp"
#include "xsdregex/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<xsdregex::XsdRegexCoreServices,
                             xsdregex::XsdRegexSharedCoreServices,
                             xsdregex::install_core_module>();

  int seen = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (entry.path().extension() != ".xsdregex") continue;
      ++seen;

      const std::string text = cursiv::test::readFile(entry.path().string());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<xsdregex::ast::RegExp>();
      CHECK(root != nullptr);
    }
  }
  for (const std::string& text :
       {std::string("\xc3", 1), std::string("\x80", 1),
        std::string("\xc0\xaf", 2), std::string("\xed\xa0\x80", 3),
        std::string("[\xc3]", 3), std::string("\xf4\x90\x80\x80", 4)}) {
    const auto result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto text : {"é", "😀", "[😀-🙏]"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
  }
  CHECK(seen != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("xsdregex_grammar_test");
}
