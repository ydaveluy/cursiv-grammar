// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check the tree.

#include <array>
#include <filesystem>
#include <string>

#include "bibcode/CoreServices.hpp"
#include "bibcode/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

void regressions(const auto& language) {
  for (const std::string_view text :
       {"2020A&A...641A...6P", "2020A&AS..641....6.", "2020ApJ...900....13",
        "2020ApJ...900....1_"}) {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* root = cursiv::ast_cast<bibcode::ast::Bibcode>(parsed.value);
    CHECK(root);
    const std::array<std::string_view, 6> fields = {root->year,   root->publish,
                                                    root->volume, root->section,
                                                    root->page,   root->author};
    constexpr std::array<std::size_t, 7> positions = {0, 4, 9, 13, 14, 18, 19};
    for (std::size_t i = 0; i < fields.size(); ++i) {
      CHECK(fields[i] ==
            text.substr(positions[i], positions[i + 1] - positions[i]));
    }
    CHECK(cursiv::test::validationHelper(language.language, std::string(text))
              .diagnostics.empty());
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, " \t2020A&A...641A...6P\r\n");
    const auto* root = cursiv::ast_cast<bibcode::ast::Bibcode>(parsed.value);
    CHECK(root && root->year == "2020" && root->publish == "A&A.." &&
          root->author == "P");
  }
  struct Invalid {
    std::string text;
    std::string_view code;
    std::size_t begin, end;
  };
  for (const auto& item :
       {Invalid{"20X0ApJ...900....1A", "bibcode.year", 0, 4},
        Invalid{"2020A A...900....1A", "bibcode.field", 4, 9},
        Invalid{"2020ApJ...900....1\t", "bibcode.field", 18, 19},
        Invalid{std::string("2020ApJ...900....1\0", 19), "bibcode.field", 18,
                19}}) {
    cursiv::test::expectCleanParse(*language.language.parser, item.text,
                                   item.text);

    const auto diagnostics =
        cursiv::test::validationHelper(language.language, item.text)
            .diagnostics;
    CHECK(diagnostics.size() == 1 && diagnostics[0].code &&
          diagnostics[0].code->isString() &&
          diagnostics[0].code->string() == item.code &&
          diagnostics[0].range.begin == item.begin &&
          diagnostics[0].range.end == item.end);
  }
}

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<bibcode::BibcodeCoreServices,
                             bibcode::BibcodeSharedCoreServices,
                             bibcode::install_core_module>();

  regressions(language);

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

    const auto* const root = result.valueAs<bibcode::ast::Bibcode>();
    CHECK(root != nullptr);
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bibcode_grammar_test");
}
