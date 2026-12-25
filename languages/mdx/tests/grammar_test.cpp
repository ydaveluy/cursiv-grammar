// The smoke test of the language: parse every corpus example, and check
// that a document's fields read back the values it declares.

#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "key_segments.hpp"
#include "mdx/CoreServices.hpp"
#include "mdx/ast.hpp"
#include "query_axis_cases.hpp"

namespace {

const std::vector<const char*> kExamples = {
    CURSIV_EXAMPLE_DIR "/example1.mdx",
    CURSIV_EXAMPLE_DIR "/example2.mdx",
    CURSIV_EXAMPLE_DIR "/example3.mdx",
    CURSIV_EXAMPLE_DIR "/regional_sales_report.mdx",
};

// Constructs the corpus above never exercises: decimal numbers, CASE, the
// full logical/comparison/range ladder, NON EMPTY, DIMENSION/CELL
// PROPERTIES, WITH MEMBER/SET (`constructs.mdx`); function and chained
// method calls (`calls.mdx`); an ampersand-quoted key segment (`amp.mdx`);
// a quote-wrapped formula (`quote.mdx`).
const std::vector<const char*> kOwnDocs = {
    CURSIV_TEST_DIR "/constructs.mdx",
    CURSIV_TEST_DIR "/calls.mdx",
    CURSIV_TEST_DIR "/amp.mdx",
    CURSIV_TEST_DIR "/quote.mdx",
};

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<mdx::MdxCoreServices, mdx::MdxSharedCoreServices,
                               mdx::install_core_module>();
    cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "select {[Date].[Year].&[2003]} on 0 from [Cube]\n");
  }

  const auto language =
      cursiv::createLanguage<mdx::MdxCoreServices, mdx::MdxSharedCoreServices,
                             mdx::install_core_module>();

  check_key_segments(language.language);
  mdx_query_axes::run(language.language);

  for (const char* const path : kExamples) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<mdx::ast::SelectStatement>();
    CHECK(root != nullptr);
  }

  for (const char* const path : kOwnDocs) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }

  // example1.mdx: two axes (COLUMNS, ROWS), a cube FROM Sales, a slicer.
  {
    const std::string text = cursiv::test::readFile(kExamples[0]);
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& select =
        *static_cast<const mdx::ast::SelectStatement*>(result.value);

    REQUIRE(select.axes.size() == 2);
    CHECK(select.axes[0]->axisName == "COLUMNS");
    CHECK(select.axes[1]->axisName == "ROWS");
    REQUIRE(select.cube != nullptr);
    REQUIRE(select.cube->parts.size() == 1);
    CHECK(select.cube->parts[0] == "Sales");
    CHECK(select.slicer != nullptr);
  }

  // Microsoft's operator precedence table: `*` tighter than `+` tighter
  // than `=`, so `1 + 2 * 3 = 7` groups as `(1 + (2 * 3)) = 7`.
  {
    const std::string text = "SELECT FROM Sales WHERE 1 + 2 * 3 = 7";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, kExamples[0]);

    const auto& select =
        *static_cast<const mdx::ast::SelectStatement*>(result.value);
    const auto* const eq =
        cursiv::ast_cast<mdx::ast::BinaryExpr>(select.slicer);
    REQUIRE(eq != nullptr);
    CHECK(eq->op == mdx::ast::BinaryOp::eq);
    const auto* const add = cursiv::ast_cast<mdx::ast::BinaryExpr>(eq->left);
    REQUIRE(add != nullptr);
    CHECK(add->op == mdx::ast::BinaryOp::add);
    const auto* const mul = cursiv::ast_cast<mdx::ast::BinaryExpr>(add->right);
    REQUIRE(mul != nullptr);
    CHECK(mul->op == mdx::ast::BinaryOp::multiply);
  }

  // Microsoft's table: AND tighter than XOR tighter than OR, each its own
  // level, so `1 AND 2 XOR 3 OR 4` groups as `((1 AND 2) XOR 3) OR 4`.
  {
    const std::string text = "SELECT FROM Sales WHERE 1 AND 2 XOR 3 OR 4";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, kExamples[0]);

    const auto& select =
        *static_cast<const mdx::ast::SelectStatement*>(result.value);
    const auto* const or_ =
        cursiv::ast_cast<mdx::ast::BinaryExpr>(select.slicer);
    REQUIRE(or_ != nullptr);
    CHECK(or_->op == mdx::ast::BinaryOp::logical_or);
    const auto* const xor_ = cursiv::ast_cast<mdx::ast::BinaryExpr>(or_->left);
    REQUIRE(xor_ != nullptr);
    CHECK(xor_->op == mdx::ast::BinaryOp::logical_xor);
    const auto* const and_ = cursiv::ast_cast<mdx::ast::BinaryExpr>(xor_->left);
    REQUIRE(and_ != nullptr);
    CHECK(and_->op == mdx::ast::BinaryOp::logical_and);
  }

  // Microsoft's table ranks `:` tighter than `+`, so `a:b + c` groups
  // `(a:b) + c`.
  {
    const std::string text = "SELECT FROM Sales WHERE a:b + c";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, kExamples[0]);

    const auto& select =
        *static_cast<const mdx::ast::SelectStatement*>(result.value);
    const auto* const add =
        cursiv::ast_cast<mdx::ast::BinaryExpr>(select.slicer);
    REQUIRE(add != nullptr);
    CHECK(add->op == mdx::ast::BinaryOp::add);
    const auto* const range = cursiv::ast_cast<mdx::ast::BinaryExpr>(add->left);
    REQUIRE(range != nullptr);
    CHECK(range->op == mdx::ast::BinaryOp::range);
  }

  // CASE uses the same expression syntax; native scalar type constraints
  // require semantic analysis beyond this parser.
  {
    const std::string text =
        "SELECT FROM Sales WHERE CASE WHEN a = b THEN c ELSE d END";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, kExamples[0]);

    const auto& select =
        *static_cast<const mdx::ast::SelectStatement*>(result.value);
    CHECK(cursiv::ast_cast<mdx::ast::CaseExpr>(select.slicer) != nullptr);
  }
  {
    const std::string text =
        "SELECT FROM Sales WHERE CASE WHEN a:b THEN c ELSE d END";
    cursiv::test::expectCleanParse(*language.language.parser, text,
                                   kExamples[0]);
  }

  for (const auto source :
       {"WITH MEMBER [Measures].[x] AS 1 SELECT [Measures].[x] ON 0 FROM Sales",
        "SELECT {} ON AXIS(0) FROM Sales;", "SELECT * FROM Sales",
        "SELECT {} ON 0 FROM (SELECT {} ON 0 FROM Sales)",
        "// comment\nSELECT {} ON 0 FROM Sales -- tail\n",
        "SELECT FROM Sales WHERE a IS b:c^2 * 3 + .5e2",
        "SELECT FROM Sales WHERE Measures.CurrentMember.Value"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  {
    const auto result = language.language.parser->parse(
        "WITH MEMBER [M] AS 2 SELECT {} ON AXIS(0) FROM (SELECT FROM Sales) "
        "WHERE a IS b:c^2 * 3",
        cursiv::kNoCancel);
    const auto* q = result.valueAs<mdx::ast::SelectStatement>();
    const auto* mul =
        q ? cursiv::ast_cast<mdx::ast::BinaryExpr>(q->slicer) : nullptr;
    const auto* power =
        mul ? cursiv::ast_cast<mdx::ast::BinaryExpr>(mul->left) : nullptr;
    const auto* range =
        power ? cursiv::ast_cast<mdx::ast::BinaryExpr>(power->left) : nullptr;
    const auto* identity =
        range ? cursiv::ast_cast<mdx::ast::BinaryExpr>(range->left) : nullptr;
    REQUIRE(q);
    REQUIRE(q->formulas.size() == 1);
    REQUIRE(q->subquery);
    REQUIRE(q->axes.size() == 1);
    REQUIRE(q->axes[0]->axisFunction);
    REQUIRE(mul);
    CHECK(mul->op == mdx::ast::BinaryOp::multiply);
    REQUIRE(power);
    CHECK(power->op == mdx::ast::BinaryOp::power);
    REQUIRE(range);
    CHECK(range->op == mdx::ast::BinaryOp::range);
    REQUIRE(identity);
    CHECK(identity->op == mdx::ast::BinaryOp::is_);
  }
  for (const auto source :
       {"SELECT FROM Sales WHERE CASE END",
        "WITH MEMBER [x] AS 1, SELECT FROM Sales", "SELECT FROM SELECT",
        "SELECT FROM Sales WHERE CREATE"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto source :
       {"SELECT {} ON columns, {} ON 0 FROM Sales",
        "SELECT {} ON 128 FROM Sales", "SELECT {} ON rows FROM Sales",
        "SELECT {} ON AXIS(0), {} ON COLUMNS FROM Sales",
        "SELECT {} ON UNKNOWN FROM Sales"}) {
    const auto result =
        cursiv::test::validationHelper(language.language, source);
    CHECK(!result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("mdx_grammar_test");
}
