#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "spass/ast.hpp"

inline std::string plain_problem(std::string_view clause,
                                 std::string_view kind = "cnf") {
  return "begin_problem(plain).\nlist_of_descriptions.\n"
         "name({*Plain*}).\nauthor({*Audit*}).\nstatus(unknown).\n"
         "description({*Syntax*}).\nend_of_list.\nlist_of_symbols.\n"
         "functions[(a,0),(f,1)].\npredicates[(p,1),(q,1),(r,0)].\n"
         "end_of_list.\nlist_of_clauses(axioms," +
         std::string(kind) +
         ").\n"
         "clause(" +
         std::string(clause) + ",test).\nend_of_list.\nend_problem.\n";
}

inline void check_plain_clauses(const auto& language) {
  const auto with_includes = [](std::string_view includes) {
    auto source = plain_problem("|| ->");
    source.insert(source.find("end_problem."), includes);
    return source;
  };
  const auto include_source = with_includes(
      "list_of_includes.\ninclude('some/path.dfg').\n"
      "include('file with spaces.dfg',[label_1,123]).\nend_of_list.\n");
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, include_source);
    const auto* root = parsed.template valueAs<spass::ast::Problem>();

    CHECK(parsed.cst().text() == include_source);
    REQUIRE(root);
    CHECK(root->name == "plain");
    REQUIRE(root->description);
    REQUIRE(root->logicalPart);
    REQUIRE(root->includes.size() == 2);
    const auto* first = root->includes[0];
    const auto* second = root->includes[1];
    CHECK(first->filename == "some/path.dfg");
    REQUIRE(!first->hasSelection);
    CHECK(first->selection.empty());
    CHECK(first->parent == root);
    CHECK(second->filename == "file with spaces.dfg");
    REQUIRE(second->hasSelection);
    CHECK(second->parent == root);
    REQUIRE(second->selection.size() == 2);
    CHECK(second->selection[0] == "label_1");
    CHECK(second->selection[1] == "123");
  }
  for (const char* includes :
       {"list_of_includes. include('f',[]). end_of_list.\n",
        "list_of_includes. include(f). end_of_list.\n",
        "list_of_includes. include('f',[x,]). end_of_list.\n",
        "list_of_includes. include('f'). end_of_list. list_of_includes. "
        "end_of_list.\n"}) {
    const std::string source = with_includes(includes);
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  for (const char* body :
       {"|| ->", "p(X) || ->", "|| p(X) ->", "|| -> p(X)",
        "not(p(X)) || q(X) -> p(f(X)) r", "|| p(X) q(X) r -> equal(f(X),a)",
        "true || false -> equal(a,a)"}) {
    const std::string source = plain_problem(body);
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* root = parsed.template valueAs<spass::ast::Problem>();

    CHECK(parsed.cst().text() == source);
    REQUIRE(root);
    REQUIRE(root->logicalPart);
    REQUIRE(root->logicalPart->clauseLists.size() == 1);
    const auto* list = root->logicalPart->clauseLists[0];
    const auto* entry = list->clauses.size() == 1 ? list->clauses[0] : nullptr;
    const auto* clause = entry && entry->clause ? *entry->clause : nullptr;
    REQUIRE(clause);
    REQUIRE(clause->plain);
    REQUIRE(!clause->isDnf);
    REQUIRE(!list->isDnf);
    REQUIRE(!clause->vars);
    CHECK(clause->literals.empty());
    CHECK(clause->parent == entry);
    for (const auto* node : parsed.nodes())
      CHECK(node == parsed.value || node->parent);
    for (const auto* item : clause->antecedent) {
      REQUIRE(item);
      CHECK(item->parent == clause);
    }
    if (std::string_view(body).starts_with("not")) {
      REQUIRE(clause->constraints.size() == 1);
      REQUIRE(clause->antecedent.size() == 1);
      REQUIRE(clause->succedent.size() == 2);
      const auto* negation =
          cursiv::ast_cast<spass::ast::AppTerm>(clause->constraints[0]);
      const auto* first =
          cursiv::ast_cast<spass::ast::AppTerm>(clause->succedent[0]);
      const auto* function =
          first && first->args.size() == 1
              ? cursiv::ast_cast<spass::ast::AppTerm>(first->args[0])
              : nullptr;
      REQUIRE(negation);
      CHECK(negation->connective == "not");
      REQUIRE(negation->args.size() == 1);
      REQUIRE(first);
      CHECK(first->symbol.refText == "p");
      REQUIRE(function);
      CHECK(function->symbol.refText == "f");
      CHECK(function->parent == first);
    }
  }
  for (const char* body :
       {"p(X) -> q(X)", "p(X)+ || -> q(X)", "|| p(X)+ q(X)+ ->", "|| p(X)+ ->",
        "|| -> q(X)+", "|| not(p(X)) ->", "|| -> or(p(X),q(X))",
        "|| -> p(not(q(X)))", "|| -> equal(a)", "p(X),q(X) || ->"}) {
    const std::string source = plain_problem(body);
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  for (const auto& source :
       {plain_problem("|| ->", "dnf"), plain_problem("or(p(a))", "dnf"),
        plain_problem("and(p(a))", "cnf")}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  for (const auto& source :
       {plain_problem("and(p(a))", "dnf"), plain_problem("or(p(a))", "cnf")}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
}
