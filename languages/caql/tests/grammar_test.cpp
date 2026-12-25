// The grammar end to end: every document under example/ and tests/ parses
// clean (recovered() false, no diagnostics, the right root type), and a few
// real field values come back out of one document's AST.

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "caql/ast.hpp"
#include "caql/generated/Caql/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"

namespace {

namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      caql::generated::Caql::createParser();
  return *p;
}

void the_examples_parse() {
  // Native CAQL call shapes from the Circonus reference manual. Preserve
  // argument names and source inputs, not just successful tokenization.
  for (const char* source :
       {"pass()", "count()", "stats:sum(){pass(),counter()}",
        "stats:sum{pass(),counter()}",
        "find('foo', start_time_offset=1d 6h, limit = 5)",
        "find('foo') | rolling:max(1hour30minutes)",
        "find('foo') | top(5, method='max')", "op:sum(VIEW_PERIOD)",
        "delay(-1.5h)", "!1 + 2", "not 1 or 0",
        "find('foo') | stats:sum{pass()}",
        "#preview\n#min_period=10\nfind('foo')"}) {
    const auto r = cursiv::test::expectCleanParse(engine(), source, source);

    CHECK(cursiv::ast_cast<caql::ast::Query>(r.value) != nullptr);
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        engine(), "find('foo') | top(5, method=p'ma%78')");
    const auto* query = cursiv::ast_cast<caql::ast::Query>(r.value);
    const auto* pipe =
        query != nullptr
            ? cursiv::ast_cast<caql::ast::PipeExpr>(query->expression)
            : nullptr;
    const auto* value =
        pipe != nullptr && pipe->args.size() == 2
            ? cursiv::ast_cast<caql::ast::StringLit>(pipe->args[1]->value)
            : nullptr;

    REQUIRE(pipe != nullptr);
    REQUIRE(pipe->args.size() == 2);
    CHECK(pipe->args[0]->name.empty());
    CHECK(pipe->args[1]->name == "method");
    REQUIRE(value != nullptr);
    CHECK(value->value == "max");
  }
  {
    const auto r =
        engine().parse("stats:sum(){pass(),counter()}", cursiv::kNoCancel);
    const auto* query = cursiv::ast_cast<caql::ast::Query>(r.value);
    const auto* call =
        query != nullptr
            ? cursiv::ast_cast<caql::ast::CallExpr>(query->expression)
            : nullptr;
    REQUIRE(call != nullptr);
    CHECK(call->args.empty());
    REQUIRE(call->sources.size() == 2);
    REQUIRE(cursiv::ast_cast<caql::ast::CallExpr>(call->sources[0]) != nullptr);
    CHECK(cursiv::ast_cast<caql::ast::CallExpr>(call->sources[1]) != nullptr);
  }
  {
    const auto r = engine().parse(
        "find('foo', start_time_offset=1d 6h, limit=5)", cursiv::kNoCancel);
    const auto* query = cursiv::ast_cast<caql::ast::Query>(r.value);
    const auto* call =
        query != nullptr
            ? cursiv::ast_cast<caql::ast::CallExpr>(query->expression)
            : nullptr;
    const auto* duration =
        call != nullptr && call->args.size() == 3
            ? cursiv::ast_cast<caql::ast::DurationLit>(call->args[1]->value)
            : nullptr;
    REQUIRE(duration != nullptr);
    CHECK(duration->text == "1d 6h");
    CHECK(call->args[1]->name == "start_time_offset");
    CHECK(call->args[2]->name == "limit");
    CHECK(call->args[2]->limit);
  }
  {
    const auto r = engine().parse("find(p'broken%GG')", cursiv::kNoCancel);
    CHECK(!r.diagnostics.empty());
  }

  std::vector<fs::path> docs;
  // CURSIV_TEST_DIR holds documents written for this port, exercising
  // constructs the upstream corpus never reaches; CURSIV_EXAMPLE_DIR is the
  // corpus itself.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".caql")
        docs.push_back(entry.path());
  REQUIRE(!docs.empty());

  fs::path readback_doc;
  for (const fs::path& doc : docs) {
    const std::string text = cursiv::test::readFile(doc.string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(engine(), text, doc.filename().string());

    const auto* const root = result.valueAs<caql::ast::Query>();
    REQUIRE(root != nullptr);
    if (doc.filename() == "s1.caql") readback_doc = doc;
  }

  REQUIRE(!readback_doc.empty());

  // Read real field values out of s1.caql's AST: a converter that silently
  // yields the wrong value, or a grouping that misfires, would still leave
  // recovered() false and the root type right.
  //
  //   (find("dur2") | stats:sum()) * (find("dur2") | stats:sum()) + 2
  const std::string text = cursiv::test::readFile(readback_doc.string());
  const cursiv::ParseResult result = engine().parse(text, cursiv::kNoCancel);
  const auto& query = *static_cast<const caql::ast::Query*>(result.value);

  REQUIRE(query.expression != nullptr);
  REQUIRE(query.expression->type ==
          &cursiv::kAstTypeTag<caql::ast::BinaryExpr>);
  const auto& top =
      *static_cast<const caql::ast::BinaryExpr*>(query.expression);
  CHECK(top.op == caql::ast::Operator::add);
  REQUIRE(top.right != nullptr);
  REQUIRE(top.right->type == &cursiv::kAstTypeTag<caql::ast::NumberLit>);
  const auto& two = *static_cast<const caql::ast::NumberLit*>(top.right);
  CHECK(two.value == 2.0);

  REQUIRE(top.left != nullptr);
  REQUIRE(top.left->type == &cursiv::kAstTypeTag<caql::ast::BinaryExpr>);
  const auto& product = *static_cast<const caql::ast::BinaryExpr*>(top.left);
  CHECK(product.op == caql::ast::Operator::multiply);

  for (const caql::ast::Expression* const side :
       {product.left, product.right}) {
    REQUIRE(side != nullptr);
    REQUIRE(side->type == &cursiv::kAstTypeTag<caql::ast::PipeExpr>);
    const auto& pipe = *static_cast<const caql::ast::PipeExpr*>(side);
    CHECK(pipe.name == "stats:sum");
    CHECK(pipe.args.empty());
    REQUIRE(pipe.operand != nullptr);
    REQUIRE(pipe.operand->type == &cursiv::kAstTypeTag<caql::ast::CallExpr>);
    const auto& call = *static_cast<const caql::ast::CallExpr*>(pipe.operand);
    CHECK(call.name == "find");
    REQUIRE(call.args.size() == 1);
    REQUIRE(call.args[0] != nullptr);
    REQUIRE(!call.args[0]->limit);
    REQUIRE(call.args[0]->value != nullptr);
    REQUIRE(call.args[0]->value->type ==
            &cursiv::kAstTypeTag<caql::ast::StringLit>);
    const auto& arg =
        *static_cast<const caql::ast::StringLit*>(call.args[0]->value);
    CHECK(arg.value == "dur2");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("caql_grammar_test");
}
