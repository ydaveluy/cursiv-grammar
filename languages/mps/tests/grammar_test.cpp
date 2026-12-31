#include "audit_regressions.hpp"
// The smoke test of the language: build the container the way a workspace
// does, read every sample, and check the tree.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "mps/CoreServices.hpp"
#include "mps/ast.hpp"
#include "quadratic_header_cases.hpp"

namespace {

std::string_view row_of(const mps::ast::Entry* entry) {
  const auto* const row = cursiv::ast_cast<mps::ast::RowEntry>(entry);
  return row ? row->row.refText : std::string_view();
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<mps::MpsCoreServices, mps::MpsSharedCoreServices,
                             mps::install_core_module>();
  audit_regressions::run(language.language, *language.shared);
  quadratic_header_cases::run(language.language);

  {
    const std::string source =
        "NAME TEST FREE\nOBJSENSE MAX\nROWS\n N COST\n L LIMIT\n"
        "COLUMNS\n X COST 1D+2 LIMIT 2\nRHS\n LIMIT 4\nENDATA\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* model = result.valueAs<mps::ast::Model>();
    const auto* column =
        model && model->columns.size() == 1
            ? cursiv::ast_cast<mps::ast::ColumnCard>(model->columns[0])
            : nullptr;

    REQUIRE(model);
    REQUIRE(model->free);
    CHECK(model->name == "TEST");
    REQUIRE(model->objectiveSenses.size() == 1);
    CHECK(model->objectiveSenses[0] == "MAX");
    REQUIRE(column);
    REQUIRE(column->entries.size() == 2);
    CHECK(column->entries[0]->value == "1D+2");
    REQUIRE(model->rhs.size() == 1);
    REQUIRE(model->rhs[0]->fields.size() == 2);
    CHECK(model->rhs[0]->fields[0] == "LIMIT");
    CHECK(model->rhs[0]->fields[1] == "4");
  }

  {
    const std::string padding(28, ' ');
    const std::string source =
        "NAME TEST\nROWS\n N COST\n L LIMIT\nCOLUMNS\n"
        "    X         COST    " +
        padding + "-3\nRHS\n    R         LIMIT   " + padding + "4.0\nENDATA\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* model = result.valueAs<mps::ast::Model>();
    const auto* column =
        model && model->columns.size() == 1
            ? cursiv::ast_cast<mps::ast::ColumnCard>(model->columns[0])
            : nullptr;

    REQUIRE(column);
    REQUIRE(column->entries.size() == 1);
    CHECK(row_of(column->entries[0]) == "COST");
    CHECK(column->entries[0]->value == "-3");
    REQUIRE(model->rhs.size() == 1);
    REQUIRE(model->rhs[0]->fields.size() == 3);
    CHECK(model->rhs[0]->fields[1] == "LIMIT");
    CHECK(model->rhs[0]->fields[2] == "4.0");
  }
  for (const std::string spaces :
       {"  ", "       ", "                 ", " \t "}) {
    const std::string pairs = "    12        COST" + spaces + "1   LIMIT  2";
    const std::string source = "NAME TEST\nROWS\n N COST\n L LIMIT\nCOLUMNS\n" +
                               pairs + "\nRHS\n" + pairs +
                               "\nBOUNDS\n MI  DE                   12\n"
                               " UP             DE       12  +2.75\nENDATA\n\t";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* model = result.valueAs<mps::ast::Model>();
    const auto* column =
        model && model->columns.size() == 1
            ? cursiv::ast_cast<mps::ast::ColumnCard>(model->columns[0])
            : nullptr;

    REQUIRE(column);
    REQUIRE(column->entries.size() == 2);
    CHECK(row_of(column->entries[0]) == "COST");
    CHECK(column->entries[0]->value == "1");
    CHECK(row_of(column->entries[1]) == "LIMIT");
    CHECK(column->entries[1]->value == "2");
    REQUIRE(model->rhs.size() == 1);
    REQUIRE(model->rhs[0]->fields.size() == 5);
    CHECK(model->rhs[0]->fields[3] == "LIMIT");
    CHECK(model->rhs[0]->fields[4] == "2");
    REQUIRE(model->bounds.size() == 2);
    REQUIRE(model->bounds[0]->fields.size() == 2);
    CHECK(model->bounds[0]->fields[0] == "DE");
    CHECK(model->bounds[0]->fields[1] == "12");
    REQUIRE(model->bounds[1]->fields.size() == 3);
    CHECK(model->bounds[1]->fields[0] == "DE");
    CHECK(model->bounds[1]->fields[1] == "12");
    CHECK(model->bounds[1]->fields[2] == "+2.75");
  }

  for (const bool fixed : {true, false}) {
    const std::string row = fixed ? "A 4 B" : "OBJ";
    const std::string columnName = fixed ? "X 2" : "X";
    const std::string boundSet = fixed ? "B 2" : "B";
    const auto field = [](std::string s) {
      s.resize(8, ' ');
      return s;
    };
    const std::string source =
        "NAME          MIXED\nROWS\n N  " + row + "\n L  LIMIT\nCOLUMNS\n    " +
        field(columnName) + "  " + field(row) +
        "             1   LIMIT                2\nBOUNDS\n" +
        (fixed ? " UP " + field(boundSet) + "  " + field(columnName) +
                     "             5"
               : " PL            B    X") +
        "\nENDATA\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* model = result.valueAs<mps::ast::Model>();
    const auto* column =
        model && model->columns.size() == 1
            ? cursiv::ast_cast<mps::ast::ColumnCard>(model->columns[0])
            : nullptr;

    REQUIRE(column);
    CHECK(column->name == columnName);
    REQUIRE(column->entries.size() == 2);
    CHECK(row_of(column->entries[0]) == row);
    CHECK(column->entries[0]->value == "1");
    CHECK(row_of(column->entries[1]) == "LIMIT");
    CHECK(column->entries[1]->value == "2");
    REQUIRE(model->bounds.size() == 1);
    REQUIRE(model->bounds[0]->fields.size() == (fixed ? 3u : 2u));
    CHECK(model->bounds[0]->fields[0] == boundSet);
    CHECK(model->bounds[0]->fields[1] == columnName);
    CHECK(!fixed || model->bounds[0]->fields[2] == "5");
  }

  for (const bool free : {false, true}) {
    const std::string source =
        std::string("NAME          TEST") + (free ? " FREE" : "") +
        "\nROWS\n N  OBJ\n L  DE\n G  F\nCOLUMNS\n"
        "    X         OBJ                  1   DE                   2\n"
        "    Y         F                    1\nRHS\n    34  DE 8    F        "
        "6\nENDATA\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* model = result.valueAs<mps::ast::Model>();

    REQUIRE(model);
    REQUIRE(model->rhs.size() == 1);
    REQUIRE(model->rhs[0]->fields.size() == (free ? 5u : 3u));
    CHECK(model->rhs[0]->fields[0] == (free ? "34" : "34  DE 8"));
    CHECK(model->rhs[0]->fields[1] == (free ? "DE" : "F"));
  }

  // The cards of every section decide the format: one card out of the columns
  // makes the whole deck free, where a blank ends a name.
  for (const bool fixed : {true, false}) {
    const std::string source =
        std::string("NAME          TEST\n* comment\n\nOBJSENSE\n") +
        "    MAX\nROWS\n N  COST\n L  LIMIT\nCOLUMNS\n"
        "    M1        'MARKER'                 'INTORG'\n"
        "    X         COST                 1   LIMIT                2\n"
        "RHS\n    R H       LIMIT                4\n"
        "RANGES\n    R G       LIMIT                1\n"
        "BOUNDS\n UP B         X                    3\n" +
        (fixed ? " FR B         X\n" : " FR B X\n") +
        "QSECTION COST\n    X         COST                 2\nENDATA\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* model = result.valueAs<mps::ast::Model>();

    REQUIRE(model);
    CHECK(model->rows.size() == 2);
    CHECK(model->columns.size() == 2);
    REQUIRE(model->rhs.size() == 1);
    REQUIRE(model->rhs[0]->fields.size() == (fixed ? 3u : 4u));
    CHECK(model->rhs[0]->fields[0] == (fixed ? "R H" : "R"));
    REQUIRE(model->ranges.size() == 1);
    CHECK(model->ranges[0]->fields[0] == (fixed ? "R G" : "R"));
    REQUIRE(model->bounds.size() == 2);
    REQUIRE(model->bounds[1]->fields.size() == 2);
    CHECK(model->bounds[1]->fields[1] == "X");
    REQUIRE(model->quadratic.size() == 1);
    CHECK(model->quadratic[0]->cards.size() == 1);
  }

  // A card named like a marker may hold more fields in a free deck, and a card
  // with an error leaves the others whole.
  {
    const std::string source =
        "NAME T\nROWS\n N C\n L R\nCOLUMNS\n M 'MARKER' 'INTORG' R 2\n"
        " X C 1 R 2\n M 'MARKER' 'INTEND'\nRHS\n RHS R 4\nENDATA\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* model = result.valueAs<mps::ast::Model>();

    REQUIRE(model);
    REQUIRE(model->columns.size() == 3);
    const auto* card =
        cursiv::ast_cast<mps::ast::ColumnCard>(model->columns[0]);
    REQUIRE(card);
    CHECK(card->name == "M");
    CHECK(card->entries.size() == 2);

    auto damaged = source;
    damaged.insert(damaged.find("\n L R"), " D");
    const auto repaired =
        language.language.parser->parse(damaged, cursiv::kNoCancel);
    const auto* rest = repaired.valueAs<mps::ast::Model>();

    CHECK(repaired.diagnostics.size() == 1);
    REQUIRE(rest);
    CHECK(rest->rows.size() == 2);
    CHECK(rest->columns.size() == 3);
    CHECK(rest->rhs.size() == 1);
  }

  // Text after the name of the NAME card is kept as a remark.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "NAME          ADLITTLE SIZE: N=97, M=57, NZ=480\nROWS\n N  C\n"
        "ENDATA\n");
    const auto* model = result.valueAs<mps::ast::Model>();

    REQUIRE(model);
    CHECK(model->name == "ADLITTLE");
    CHECK(model->remark == "SIZE: N=97, M=57, NZ=480");
    CHECK(!model->free);
  }

  const char* const samples[] = {
      CURSIV_EXAMPLE_DIR "/egout.mps",   CURSIV_EXAMPLE_DIR "/example1.mps",
      CURSIV_EXAMPLE_DIR "/sample1.mps", CURSIV_EXAMPLE_DIR "/sample2.mps",
      CURSIV_TEST_DIR "/integer.mps",
  };

  for (const char* const sample : samples) {
    const std::string text = cursiv::test::readFile(sample);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, sample);

    const auto* const root = result.valueAs<mps::ast::Model>();
    REQUIRE(root != nullptr);

    const auto& model = *root;
    REQUIRE(!model.rows.empty());
    REQUIRE(!model.columns.empty());
    CHECK((!model.rhs.empty() || !model.bounds.empty()));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("mps_grammar_test");
}
