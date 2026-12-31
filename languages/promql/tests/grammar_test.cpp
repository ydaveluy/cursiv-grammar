
#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "promql/CoreServices.hpp"
#include "promql/ast.hpp"
// The grammar end to end: every document under example/ parses clean
// (recovered() false, no diagnostics, the right root type), and a few real
// field values come back out of one document's AST.

#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "promql/generated/Promql/Module.hpp"

namespace {

namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      promql::generated::Promql::createParser();
  return *p;
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<promql::PromqlCoreServices,
                                               promql::PromqlSharedCoreServices,
                                               promql::install_core_module>();
  for (const auto source :
       {"up{,}",
        "{,}",
        "up{1=\"x\"}",
        "sum by(1)(up)",
        "sum by(,)(up)",
        "up+on(,)up",
        "sum by(a)(up) without(b)",
        "on",
        "ignoring",
        "group_left",
        "group_right",
        "bool",
        "atan2",
        "1__0",
        "1_",
        "0x__1",
        "0xff_",
        "1._0",
        "up[1M]",
        "\"a\nb\"",
        "\"\\q\"",
        "\"\\777\"",
        "\"\\uD800\"",
        "'a\\\"b'",
        "http_requests_total @ timestamp(metric_name{label=\"value\"})"}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  for (const auto source : {"{}",
                            "{job=\"\"}",
                            "{job=~\".*\"}",
                            "{job=~\"(api)?\"}",
                            "{job=~\"x|\"}",
                            "{job=~\"^[a-z]*$\"}",
                            "{job!~\"api|db\"}",
                            "{job!~\".+\",zone=\"\"}",
                            "up{job=~\"[\"}",
                            "up{job!~\"(foo\"}",
                            "up{job=~\"foo)\"}",
                            "up{a:b=\"x\"}",
                            "up{\"name\"}",
                            "up + bool up",
                            "up and on(job) group_left(foo) up",
                            "1==1",
                            "1+on(job)up",
                            "up[0s]",
                            "up[-5m]",
                            "up[1m1h]",
                            "up[1m1m]",
                            "up[500y]",
                            "up[1e20]",
                            "up[5m:1e11]",
                            "up[step():15s]",
                            "up[min_of(step(),range()):]",
                            "up offset -1e11",
                            "up offset Inf",
                            "up[5m] @ 1 offset 1e11",
                            "up @ 1e20",
                            "up @ -1e20",
                            "up[5m:0s]",
                            "1[5m:]",
                            "up @ NaN",
                            "up @ Inf",
                            "up offset 1m @ 1 offset 2m",
                            "unknown(up)",
                            "RATE(up[5m])",
                            "sum(1)",
                            "rate(up)",
                            "max_over_time(up{job=\"api\"})",
                            "rate()",
                            "1+up[5m]",
                            "\"a\"+\"b\"",
                            "up[5m/0]",
                            "up+on(a)group_left(a)up"}) {
    CHECK(!cursiv::test::validationHelper(language.language, source)
               .diagnostics.empty());
  }
  for (const auto source : {"up{job=\"x\",}",
                            "up{\"a:b\"=\"x\"}",
                            "{job=~\"[a-z]+\"}",
                            "{job!~\"(api)?\"}",
                            "{job=~\"x|\",zone=\"eu\"}",
                            "{job!~\".*\"}",
                            "{job=~\"(a|b)c?\"}",
                            "{job=~`\\[x\\]`}",
                            "up{job=~\"(api)?\"}",
                            "up @ 1e11",
                            "up[1e9]",
                            "up offset -1e9",
                            "up[(0s)]",
                            "up[1h:(0s)]",
                            "up[step()*3:step()]",
                            "up[range()]",
                            "up offset NaN",
                            "max_over_time(up{job=\"api\"}[5m])",
                            "{job!=\"\"}",
                            "{\"metric name\"}",
                            "1==bool 1",
                            "rate(up[5m])",
                            "up[5.5]",
                            "up[+5m]",
                            "up[STEP()]",
                            "up[RANGE()]",
                            "up offset 0s",
                            "up offset -1m",
                            "up[5m-5m]",
                            "0s",
                            "1 </ 2",
                            "1e-999",
                            "0x_FF",
                            "by",
                            "offset",
                            "fill",
                            "range",
                            "up + fill",
                            "sum by(on)(up)",
                            "up{on=\"x\"}",
                            "sum by()(up)",
                            "up+on()up",
                            "sum by(a:b)(up)",
                            "`raw\ntext`"}) {
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, "1e-999");
    const auto* p = r.valueAs<promql::ast::Query>();
    const auto* n =
        p ? cursiv::ast_cast<promql::ast::NumberLit>(p->expression) : nullptr;
    REQUIRE(n);
    CHECK(n->value == 0);
  }
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "foo @ 123 + bar");

    const auto* q = r.valueAs<promql::ast::Query>();
    const auto* bin =
        q ? cursiv::ast_cast<promql::ast::BinaryExpr>(q->expression) : nullptr;
    REQUIRE(bin);
    CHECK(cursiv::ast_cast<promql::ast::Timestamped>(bin->left));
  }
  for (const char* text : {"foo @ 123 ^ bar", "foo ^ bar @ 123"}) {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto* query = r.valueAs<promql::ast::Query>();
    const auto* power =
        query ? cursiv::ast_cast<promql::ast::BinaryExpr>(query->expression)
              : nullptr;
    REQUIRE(power);
    CHECK(power->op == promql::ast::Operator::pow);
    const bool left = std::string_view(text).starts_with("foo @");
    CHECK(cursiv::ast_cast<promql::ast::Timestamped>(left ? power->left
                                                          : power->right));
  }
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "foo @ 123 ^ -2");

    const auto* query = r.valueAs<promql::ast::Query>();
    const auto* power =
        query ? cursiv::ast_cast<promql::ast::BinaryExpr>(query->expression)
              : nullptr;
    REQUIRE(power);
    REQUIRE(cursiv::ast_cast<promql::ast::Timestamped>(power->left));
    CHECK(cursiv::ast_cast<promql::ast::UnaryExpr>(power->right));
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "foo @ start() offset 5m");
  }
  {
    auto doc = language.shared->documentFactory->fromString(
        "sum(foo) @ 1", "file:///audit.promql", cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
  {
    auto doc = language.shared->documentFactory->fromString(
        "foo @ timestamp(bar)", "file:///audit.promql", cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
  for (const auto& [text, message] :
       {std::pair{"up[1e20:5m]", "A range must be a duration expression."},
        std::pair{"up[step():5m]",
                  "A subquery range must contain a duration literal."}}) {
    const auto result = cursiv::test::validationHelper(language.language, text);
    REQUIRE(result.diagnostics.size() == 1);
    CHECK(result.diagnostics.front().message == message);
  }
  for (const char* text : {"foo[up]", "foo offset up"}) {
    auto doc = language.shared->documentFactory->fromString(
        text, "file:///duration.promql", cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
}

namespace {

void the_examples_parse() {
  promql_audit::run(engine());
  audit_regression();
  std::vector<fs::path> docs;
  // CURSIV_TEST_DIR holds documents written for this port, exercising
  // constructs the upstream corpus never reaches; CURSIV_EXAMPLE_DIR is the
  // corpus itself.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".promql")
        docs.push_back(entry.path());
  REQUIRE(!docs.empty());

  fs::path readback_doc;
  for (const fs::path& doc : docs) {
    const std::string text = cursiv::test::readFile(doc.string());
    CHECK(!text.empty());
    // This historical example is native-invalid: @ accepts a numeric
    // timestamp or start()/end(), never an arbitrary function expression.
    // Keep the original input as a negative regression rather than asking
    // the grammar to repair it into a different query.
    if (doc.filename() == "at_modifier_expression.promql") {
      const cursiv::ParseResult result =
          engine().parse(text, cursiv::kNoCancel);
      REQUIRE(!result.accepted || result.cst().recovered() ||
              !result.diagnostics.empty());
      continue;
    }
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(engine(), text, doc.string());
    const auto* const root = result.valueAs<promql::ast::Query>();
    REQUIRE(root != nullptr);
    if (doc.filename() == "vector_match_operation.promql") readback_doc = doc;
  }

  REQUIRE(!readback_doc.empty());

  // Read real field values out of one document's AST: a converter or a
  // grouping that silently misfires would still leave `recovered()` false
  // and the root type right, so only reading the fields back catches it.
  //
  //   max by (very, second)(foo_metric{very=~'important', something='else'})
  //     > 0 AND ON(host,project)(metric_name) > 0
  const std::string text = cursiv::test::readFile(readback_doc.string());
  const cursiv::ParseResult result = engine().parse(text, cursiv::kNoCancel);
  const auto& query = *static_cast<const promql::ast::Query*>(result.value);

  REQUIRE(query.expression != nullptr);
  REQUIRE(query.expression->type ==
          &cursiv::kAstTypeTag<promql::ast::BinaryExpr>);
  const auto& top =
      *static_cast<const promql::ast::BinaryExpr*>(query.expression);
  CHECK(top.op == promql::ast::Operator::logical_and);
  REQUIRE(top.matching != nullptr);
  REQUIRE(!top.matching->ignoring);
  REQUIRE(top.matching->labels.size() == 2);
  CHECK(top.matching->labels[0] == "host");
  CHECK(top.matching->labels[1] == "project");

  REQUIRE(top.left != nullptr);
  REQUIRE(top.left->type == &cursiv::kAstTypeTag<promql::ast::BinaryExpr>);
  const auto& leftCompare =
      *static_cast<const promql::ast::BinaryExpr*>(top.left);
  CHECK(leftCompare.op == promql::ast::Operator::gt);
  REQUIRE(leftCompare.left != nullptr);
  REQUIRE(leftCompare.left->type ==
          &cursiv::kAstTypeTag<promql::ast::AggregationExpr>);
  const auto& agg =
      *static_cast<const promql::ast::AggregationExpr*>(leftCompare.left);
  CHECK(agg.op == "max");
  REQUIRE(agg.hasGrouping);
  REQUIRE(!agg.without);
  REQUIRE(agg.groupBy.size() == 2);
  CHECK(agg.groupBy[0] == "very");
  CHECK(agg.groupBy[1] == "second");
  REQUIRE(agg.args.size() == 1);
  REQUIRE(agg.args[0]->type == &cursiv::kAstTypeTag<promql::ast::Selector>);
  const auto& sel = *static_cast<const promql::ast::Selector*>(agg.args[0]);
  CHECK(sel.metric == "foo_metric");
  REQUIRE(sel.matchers.size() == 2);
  CHECK(sel.matchers[0]->name == "very");
  CHECK(sel.matchers[0]->op == promql::ast::Operator::re);
  CHECK(sel.matchers[0]->value == "important");
  CHECK(sel.matchers[1]->name == "something");
  CHECK(sel.matchers[1]->op == promql::ast::Operator::eq);
  CHECK(sel.matchers[1]->value == "else");

  REQUIRE(top.right != nullptr);
  REQUIRE(top.right->type == &cursiv::kAstTypeTag<promql::ast::BinaryExpr>);
  const auto& rightCompare =
      *static_cast<const promql::ast::BinaryExpr*>(top.right);
  CHECK(rightCompare.op == promql::ast::Operator::gt);
  REQUIRE(rightCompare.left != nullptr);
  REQUIRE(rightCompare.left->type ==
          &cursiv::kAstTypeTag<promql::ast::Selector>);
  const auto& rightSel =
      *static_cast<const promql::ast::Selector*>(rightCompare.left);
  CHECK(rightSel.metric == "metric_name");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("promql_grammar_test");
}
