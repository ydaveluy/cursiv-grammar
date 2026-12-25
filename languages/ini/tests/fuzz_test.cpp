#include <random>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "ini/CoreServices.hpp"

namespace {

void the_examples_parse() {
  auto language =
      cursiv::createLanguage<ini::IniCoreServices, ini::IniSharedCoreServices,
                             ini::install_core_module>();
  std::mt19937 random(0x5eed02);
  constexpr std::string_view values[] = {
      "001", "true", "bare text", "\"quoted\"", "#; punctuation", "é 你好", ""};
  constexpr std::string_view endings[] = {"\n", "\r", "\r\n"};
  for (int i = 0; i < 400; ++i) {
    const std::string eol(endings[random() % 3]);
    const std::string_view value = values[random() % 7];
    const std::string separator = random() % 2 ? " = " : ": ";
    std::string source =
        "# comment" + eol + "root" + separator + std::string(value) + eol;
    source += "[ a section ]" + eol + "multi" + separator + std::string(value) +
              eol + "  continuation" + eol;
    source += "  another=line" + eol + "flag" + eol + "empty=";
    if (random() % 2) source += eol;
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = parsed.valueAs<ini::ast::Document>();
    REQUIRE(doc);

    std::string rebuilt;
    for (const auto* line : doc->lines) {
      rebuilt += ini::source_text(*line);
      rebuilt += line->ending;
    }
    const auto result = language.language.reader->read(*doc);
    CHECK(rebuilt == source);
    CHECK(result.issues.empty());
    REQUIRE(result.sections.size() == 2);
    REQUIRE(result.sections[0].entries.size() == 1);
    REQUIRE(result.sections[1].entries.size() == 3);
    const auto& options = result.sections[1].entries;
    CHECK(result.sections[0].entries[0].value == value);
    CHECK(options[0].value ==
          std::string(value) + "\ncontinuation\nanother=line");
    REQUIRE(!options[1].hasValue);
    REQUIRE(options[2].hasValue);
    CHECK(options[2].value.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("ini_fuzz_test");
}
