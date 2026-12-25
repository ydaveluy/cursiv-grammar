#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "spl/ast.hpp"
#include "spl/generated/Spl/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = spl::generated::Spl::createParser();

  namespace ast = spl::ast;
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "search foo | lookup local=\"yes\" update=f prices.csv sku AS id, "
        "region "
        "OUTPUTNEW price AS amount, currency status AS state");
    const auto* q = result.valueAs<ast::Query>();
    const auto* lookup =
        q && q->pipeline.size() == 1 && q->pipeline[0]->operations.size() == 1
            ? as<ast::Lookup>(q->pipeline[0]->operations[0])
            : nullptr;
    CHECK(lookup && lookup->table == "prices.csv" && lookup->local &&
          !lookup->update && lookup->outputNew && lookup->inputs.size() == 2 &&
          lookup->outputs.size() == 3 &&
          lookup->inputs[0]->tableField == "sku" &&
          lookup->inputs[0]->eventField == "id" &&
          lookup->inputs[1]->tableField == "region" &&
          lookup->inputs[1]->eventField.empty() &&
          lookup->outputs[0]->tableField == "price" &&
          lookup->outputs[0]->eventField == "amount" &&
          lookup->outputs[1]->tableField == "currency" &&
          lookup->outputs[1]->eventField.empty() &&
          lookup->outputs[2]->tableField == "status" &&
          lookup->outputs[2]->eventField == "state");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        R"(search lookup | eval x=lookup(v) | join k [| lookup tab/x OUTPUT-price/*key*/ AS "AS"])");
    const auto* query = result.valueAs<ast::Query>();
    const auto* join =
        query && query->pipeline.size() == 2 ? query->pipeline[1] : nullptr;
    const auto* nested =
        join && join->subquery ? join->subquery->init : nullptr;
    const auto* lookup = nested && nested->operations.size() == 1
                             ? as<ast::Lookup>(nested->operations[0])
                             : nullptr;
    const auto* eval =
        join && query->pipeline[0]->operations.size() == 1
            ? as<ast::Comparison>(query->pipeline[0]->operations[0])
            : nullptr;
    const auto* call = eval ? as<ast::FuncCall>(eval->value) : nullptr;
    CHECK(call && call->name == "lookup" && lookup &&
          lookup->table == "tab/x" && lookup->inputs.size() == 1 &&
          lookup->inputs[0]->tableField == "OUTPUT-price" &&
          lookup->inputs[0]->eventField == "AS" && lookup->outputs.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "| tstats min(price) AS low, count FROM datamodel=Shop "
        "WHERE (status=200 active=1) BY _time, user span=1h");
    const auto* query = result.valueAs<ast::Query>();
    const auto* cmd = query ? query->init : nullptr;
    const auto* first = cmd && cmd->operations.size() == 8
                            ? as<ast::Alias>(cmd->operations[0])
                            : nullptr;
    const auto* min = first ? as<ast::FuncCall>(first->value) : nullptr;
    const auto* filter =
        first ? as<ast::BoolCombine>(cmd->operations[5]) : nullptr;
    const auto* group = first ? as<ast::ByClause>(cmd->operations[6]) : nullptr;
    CHECK(min && min->name == "min" && min->args.size() == 1 &&
          first->name == "low" && filter && filter->op == ast::BoolOp::and_ &&
          group && group->fields.size() == 2 && group->fields[0] == "_time" &&
          group->fields[1] == "user");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "| rest splunk_server=local /servicesNS/-/-/jobs count=3 "
        "| fields - author, temp*");
    const auto* query = result.valueAs<ast::Query>();
    const auto* args =
        query && query->init && query->init->operations.size() == 3
            ? as<ast::BareExpr>(query->init->operations[1])
            : nullptr;
    const auto* resource = args ? as<ast::PathExpr>(args->value) : nullptr;
    const auto* fields =
        query && query->pipeline.size() == 1 ? query->pipeline[0] : nullptr;
    const auto* last = fields && fields->operations.size() == 3
                           ? as<ast::BareExpr>(fields->operations[2])
                           : nullptr;
    const auto* pattern = last ? as<ast::Glob>(last->value) : nullptr;
    CHECK(resource && resource->segments.size() == 4 &&
          resource->segments[1] == "-" && resource->segments[3] == "jobs" &&
          pattern && pattern->trailingStar);
  }
  for (const auto source :
       {"| gentimes end=-1 start=4/25/22 increment=3h",
        "| inputintelligence feed fields=ip,description append=false"}) {
    const auto result = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* query = result.valueAs<ast::Query>();
    CHECK(query && query->init && query->init->operations.size() == 3);
  }
  for (const auto source :
       {"search x | lookup t", "search x | lookup t x AS",
        "search x | lookup t x OUTPUT", "| lookup t x, OUTPUT y",
        "search x | lookup t x OUTPUT y,,z", "| tstats NOT now()",
        "| tstats sum()", "| tstats sum(foo*)", "| gentimes end=-2",
        "| rest /a /b", "| inputintelligence feed extra", "| fields a,,b"}) {
    const auto result = parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "host=web AND status=200 OR action=add | where host=web AND status=200 "
        "OR action=add");

    const auto* query = result.valueAs<ast::Query>();
    const auto* search =
        query && query->init && query->init->operations.size() == 1
            ? as<ast::BoolCombine>(query->init->operations[0])
            : nullptr;
    const auto* where =
        query && query->pipeline.size() == 1 &&
                query->pipeline[0]->operations.size() == 1
            ? as<ast::BoolCombine>(query->pipeline[0]->operations[0])
            : nullptr;
    CHECK(search && search->op == ast::BoolOp::and_ &&
          as<ast::BoolCombine>(search->right) &&
          as<ast::BoolCombine>(search->right)->op == ast::BoolOp::or_);
    CHECK(where && where->op == ast::BoolOp::or_ &&
          as<ast::BoolCombine>(where->left) &&
          as<ast::BoolCombine>(where->left)->op == ast::BoolOp::and_);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "| makeresults | eval x=if(status==200 OR status==201 AND NOT "
        "isnull(user), 1, 0) | head | reverse");

    const auto* query = result.valueAs<ast::Query>();
    const auto* assignment =
        query && query->pipeline.size() == 3 &&
                query->pipeline[0]->operations.size() == 1
            ? as<ast::Comparison>(query->pipeline[0]->operations[0])
            : nullptr;
    const auto* call =
        assignment ? as<ast::FuncCall>(assignment->value) : nullptr;
    const auto* logical = call && call->args.size() == 3
                              ? as<ast::ValueBoolean>(call->args[0])
                              : nullptr;
    const auto* conjunction =
        logical ? as<ast::ValueBoolean>(logical->right) : nullptr;
    CHECK(query && query->init && query->init->commandName == "makeresults" &&
          query->init->operations.empty() && call && call->name == "if" &&
          logical && logical->op == ast::BoolOp::or_ && conjunction &&
          conjunction->op == ast::BoolOp::and_ &&
          as<ast::ValueComparison>(logical->left) &&
          as<ast::ValueNegation>(conjunction->right) &&
          query->pipeline[1]->commandName == "head" &&
          query->pipeline[1]->operations.empty() &&
          query->pipeline[2]->commandName == "reverse");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "index=web earliest=-h latest=\"-2months@month\" | search a AND b OR "
        "c");

    const auto* query = result.valueAs<ast::Query>();
    const auto* time =
        query && query->init && query->init->operations.size() == 3
            ? as<ast::Comparison>(query->init->operations[2])
            : nullptr;
    const auto* date = time ? as<ast::DateLit>(time->value) : nullptr;
    const auto* search =
        query && query->pipeline.size() == 1 &&
                query->pipeline[0]->operations.size() == 1
            ? as<ast::BoolCombine>(query->pipeline[0]->operations[0])
            : nullptr;
    CHECK(date && date->text == "\"-2months@month\"" && search &&
          search->op == ast::BoolOp::and_ &&
          as<ast::BoolCombine>(search->right));
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "`src` a=1 ```note```\n| stats count, sum(b) AS s by c, d\n"
        "| eval u=1, v=2\n| rename p.* AS *, q AS \"Q q\"\n"
        "| `drop(\"P\", two words)`\n| where lower(u)=lower(v)");

    const auto* query = result.valueAs<ast::Query>();
    REQUIRE(query && query->init && query->pipeline.size() == 5);
    const auto* head = query->init->operations.size() == 2
                           ? as<ast::BareExpr>(query->init->operations[0])
                           : nullptr;
    const auto* source = head ? as<ast::MacroCall>(head->value) : nullptr;
    CHECK(source && source->name == "src" && source->args.empty());
    const auto& stats = query->pipeline[0]->operations;
    const auto* by = stats.size() == 3 ? as<ast::ByClause>(stats[2]) : nullptr;
    CHECK(by && by->fields.size() == 2 && by->fields[1] == "d");
    CHECK(query->pipeline[1]->operations.size() == 2);
    const auto& renames = query->pipeline[2]->operations;
    const auto* all =
        renames.size() == 2 ? as<ast::Alias>(renames[0]) : nullptr;
    const auto* quoted = all ? as<ast::Alias>(renames[1]) : nullptr;
    CHECK(all && all->name == "*" && quoted && quoted->name == "Q q");
    const auto& stage = query->pipeline[3]->operations;
    const auto* bare =
        stage.size() == 1 ? as<ast::BareExpr>(stage[0]) : nullptr;
    const auto* drop = bare ? as<ast::MacroCall>(bare->value) : nullptr;
    CHECK(drop && drop->name == "drop" && drop->args.size() == 2 &&
          drop->args[0] == "P" && drop->args[1] == "two words");
    const auto& filter = query->pipeline[4]->operations;
    const auto* test =
        filter.size() == 1 ? as<ast::BareExpr>(filter[0]) : nullptr;
    const auto* compare =
        test ? as<ast::ValueComparison>(test->value) : nullptr;
    CHECK(compare && compare->op == ast::CompareOp::eq);
  }
  for (const auto source :
       {"index=web earliest=\"-24h", "index=web earliest=-24h\"",
        "index=web earliest=\"now"}) {
    const auto result = parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace audit_regressions
