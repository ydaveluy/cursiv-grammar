// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a Cql at the root.

#include <filesystem>
#include <string>

#include "cql/CoreServices.hpp"
#include "cql/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace fs = std::filesystem;

const cql::ast::BooleanExpr* as_boolean_expr(const cql::ast::Clause* node) {
  return (node != nullptr &&
          node->type == &cursiv::kAstTypeTag<cql::ast::BooleanExpr>)
             ? static_cast<const cql::ast::BooleanExpr*>(node)
             : nullptr;
}

// The document text must outlive every read of the tree below, so it stays
// local to the caller, never returned from here.
const cql::ast::Clause* top_clause(const cursiv::ParseResult& result) {
  if (result.value == nullptr ||
      result.value->type != &cursiv::kAstTypeTag<cql::ast::Cql>)
    return nullptr;
  return static_cast<const cql::ast::Cql*>(result.value)->clause;
}

// CQL gives AND/OR/NOT/PROX no relative precedence: every boolean group
// chains at one level, strictly left to right (searchRetrieve: Part 5,
// CQL v1.2, section 3.7, "Boolean operators all have the same precedence;
// they are evaluated left-to-right").
void check_boolean_left_to_right(const auto& language) {
  {
    const std::string text = "a AND b OR c";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* top = as_boolean_expr(top_clause(result));
    REQUIRE(top != nullptr);
    CHECK(top->group->op == "OR");
    const auto* left = as_boolean_expr(top->left);
    REQUIRE(left != nullptr);
    CHECK(left->group->op == "AND");
  }
  {
    const std::string text = "a OR b AND c";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* top = as_boolean_expr(top_clause(result));
    REQUIRE(top != nullptr);
    CHECK(top->group->op == "AND");
    const auto* left = as_boolean_expr(top->left);
    REQUIRE(left != nullptr);
    CHECK(left->group->op == "OR");
  }
  {
    // NOT is binary (set difference), never a unary prefix: `a NOT b` is
    // its own BooleanExpr, not a marker on `b`.
    const std::string text = "a NOT b AND c";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* top = as_boolean_expr(top_clause(result));
    REQUIRE(top != nullptr);
    CHECK(top->group->op == "AND");
    const auto* left = as_boolean_expr(top->left);
    REQUIRE(left != nullptr);
    CHECK(left->group->op == "NOT");
  }
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<cql::CqlCoreServices, cql::CqlSharedCoreServices,
                             cql::install_core_module>();

  {
    const std::string source =
        ">dc=\"info:srw/context-sets/1/dc-v1.1\" "
        "(dc.title any/relevant fish pRoX/distance<=3/unit=word dc.subject = "
        "\"\") "
        "sortBy dc.date/sort.descending dc.title";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* root = result.valueAs<cql::ast::Cql>();
    const auto* group =
        root ? cursiv::ast_cast<cql::ast::GroupClause>(root->clause) : nullptr;
    const auto* boolean =
        group && group->query
            ? cursiv::ast_cast<cql::ast::BooleanExpr>(group->query->clause)
            : nullptr;
    const auto* left =
        boolean ? cursiv::ast_cast<cql::ast::SearchClause>(boolean->left)
                : nullptr;
    const auto* right =
        boolean ? cursiv::ast_cast<cql::ast::SearchClause>(boolean->right)
                : nullptr;

    REQUIRE(root);
    REQUIRE(root->prefixes.size() == 1);
    CHECK(root->prefixes[0]->prefix == "dc");
    REQUIRE(root->sortSpec.size() == 2);
    REQUIRE(root->sortSpec[0]->modifiers.size() == 1);
    REQUIRE(boolean);
    CHECK(boolean->group->op == "pRoX");
    REQUIRE(boolean->group->modifiers.size() == 2);
    CHECK(boolean->group->modifiers[0]->comparitor == "<=");
    CHECK(boolean->group->modifiers[0]->value == "3");
    REQUIRE(left);
    REQUIRE(left->relation);
    REQUIRE(left->relation->modifiers.size() == 1);
    REQUIRE(right);
    CHECK(right->term.empty());
  }

  const struct {
    const char* source;
    const char* expected;
  } quoted_terms[] = {{R"(dc.title = "a\"b")", "a\"b"},
                      {R"(dc.title = "a\\b\*c\?d")", R"(a\\b\*c\?d)"},
                      {R"(dc.title = "a\\\"b")", R"(a\\"b)"},
                      {R"(dc.title = "")", ""}};
  for (const auto& test : quoted_terms) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, test.source, test.source);
    const auto* root = result.valueAs<cql::ast::Cql>();
    const auto* clause =
        root ? cursiv::ast_cast<cql::ast::SearchClause>(root->clause) : nullptr;

    REQUIRE(clause);
    CHECK(clause->term == test.expected);
  }

  check_boolean_left_to_right(language);

  int count = 0;
  for (const char* const dir :
       {CURSIV_EXAMPLE_DIR "/example", CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".cql")
        continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<cql::ast::Cql>();
      CHECK(root != nullptr);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("cql_grammar_test");
}
