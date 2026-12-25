// The grammar end to end: every document under example/ (the upstream
// corpus) and tests/ (this port's own coverage, never counted as corpus)
// parses clean, and one document's AST is read back to check the
// converters (StringLit, NumberLit, PathExpr).

#include <filesystem>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "jpa/CoreServices.hpp"
#include "jpa/ast.hpp"
#include "native_followup_cases.hpp"

namespace {

namespace fs = std::filesystem;

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<jpa::JpaCoreServices, jpa::JpaSharedCoreServices,
                               jpa::install_core_module>();
    cursiv::test::expectCleanParse(*audit_language.language.parser,
                                   "select e from Employee e\n");
  }

  const auto language =
      cursiv::createLanguage<jpa::JpaCoreServices, jpa::JpaSharedCoreServices,
                             jpa::install_core_module>();

  jpa_native_followup::run(language);

  // example1.jpql ("SELECT f FROM Country") has no alias -- JPQL always
  // requires one in a range_variable_declaration. Required
  // to carry a diagnostic, not merely tolerated.
  static constexpr std::string_view kExpectedFailure = "example1.jpql";

  int count = 0;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR "/example")) {
    if (!entry.is_regular_file() || entry.path().extension() != ".jpql")
      continue;
    ++count;
    const bool wantsDiagnostic = entry.path().filename() == kExpectedFailure;

    const std::string text = cursiv::test::readFile(entry.path().string());
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const bool clean = !result.cst().recovered() && result.diagnostics.empty();
    REQUIRE(clean != wantsDiagnostic);
    if (wantsDiagnostic) continue;
    const auto* const root = result.valueAs<jpa::ast::Document>();
    CHECK(root != nullptr);
  }
  REQUIRE(count != 0);

  // This port's own coverage documents, one statement per file: never
  // counted as corpus, so they live here rather than under example/.
  static constexpr const char* kCoverage[] = {
      "coverage_select.jpql", "coverage_functions.jpql",
      "coverage_joins.jpql",  "coverage_subquery_alias.jpql",
      "coverage_update.jpql", "coverage_delete.jpql",
  };
  for (const char* const name : kCoverage) {
    const fs::path path = fs::path(CURSIV_TEST_DIR) / name;
    const std::string text = cursiv::test::readFile(path.string());
    REQUIRE(!text.empty());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<jpa::ast::Document>();
    CHECK(root != nullptr);
  }

  // Read real field values back out of the select coverage document: a
  // converter that silently yields the wrong value passes every structural
  // check above.
  {
    const fs::path path = fs::path(CURSIV_TEST_DIR) / "coverage_select.jpql";
    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& doc = *static_cast<const jpa::ast::Document*>(result.value);
    CHECK(doc.statement != nullptr &&
          doc.statement->type ==
              &cursiv::kAstTypeTag<jpa::ast::SelectStatement>);
    if (doc.statement != nullptr &&
        doc.statement->type ==
            &cursiv::kAstTypeTag<jpa::ast::SelectStatement>) {
      const auto& select =
          *static_cast<const jpa::ast::SelectStatement*>(doc.statement);
      CHECK(select.distinct);
      CHECK(!select.from.empty() &&
            select.from[0]->type == &cursiv::kAstTypeTag<jpa::ast::IdVarDecl>);
      if (!select.from.empty() &&
          select.from[0]->type == &cursiv::kAstTypeTag<jpa::ast::IdVarDecl>) {
        const auto& idvar =
            *static_cast<const jpa::ast::IdVarDecl*>(select.from[0]);
        CHECK(idvar.range != nullptr && idvar.range->schemaName == "Order" &&
              idvar.range->alias == "o");
        CHECK(idvar.joins.size() == 1 && idvar.joins[0]->alias == "i" &&
              idvar.joins[0]->kind == jpa::ast::JoinKind::left);
      }
      CHECK(select.orderBy.size() == 1 && select.orderBy[0]->descending);
    }
  }

  // comparison_expression is one relation, not a chain (Jakarta Persistence
  // Query Language BNF): `o.a = o.b = o.c` must carry a diagnostic, the
  // same way `o.a = o.b AND o.b = o.c` would have to be spelled out.
  {
    const std::string text = "SELECT o FROM Order o WHERE o.a = o.b = o.c";
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK((result.cst().recovered() || !result.diagnostics.empty()));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("jpa_grammar_test");
}
