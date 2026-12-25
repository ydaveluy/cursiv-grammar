#include "value_regressions.hpp"
// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "csv/CoreServices.hpp"
#include "csv/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<csv::CsvCoreServices, csv::CsvSharedCoreServices,
                             csv::install_core_module>();

  value_regressions::run(language);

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

    const auto* const root = result.valueAs<csv::ast::Doc>();
    CHECK(root != nullptr);
  }

  // A document does not imply a header or a final line ending. Blank
  // fields and actual blank lines still have their own positions.
  for (const auto& [text, rowCount] :
       {std::pair<std::string_view, std::size_t>{"", 0},
        {"a,b", 1},
        {"a,b\n", 1},
        {"a,b\r\nc,d", 2},
        {",,\n\n", 2}}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* doc = result.value && result.value->type ==
                                          &cursiv::kAstTypeTag<csv::ast::Doc>
                          ? static_cast<const csv::ast::Doc*>(result.value)
                          : nullptr;
    CHECK(doc && doc->rows.size() == rowCount &&
          (text != ",,\n\n" || (doc->rows[0]->fields.size() == 3 &&
                                doc->rows[1]->fields.size() == 1)));
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("csv_grammar_test");
}
