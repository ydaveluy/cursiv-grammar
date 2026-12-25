#include <filesystem>
#include <memory>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "lucene/CoreServices.hpp"
#include "lucene/Value.hpp"
#include "lucene/generated/Lucene/Module.hpp"
namespace a = lucene::ast;
namespace {}

namespace {

// namespace
void the_examples_parse() {
  const auto language = cursiv::createLanguage<lucene::LuceneCoreServices,
                                               lucene::LuceneSharedCoreServices,
                                               lucene::install_core_module>();
  const auto& parser = language.language.parser;
  {
    a::QuotedTerm incomplete;
    CHECK(!lucene::quoted_value(incomplete).error.empty());
    incomplete.raw = "\"";
    CHECK(!lucene::quoted_value(incomplete).error.empty());
    a::RangeBound bound;
    bound.quoted = true;
    CHECK(!lucene::bound_value(bound).error.empty());
  }
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (file.path().extension() != ".lucene") continue;

    const std::string text = cursiv::test::readFile(file.path().string());
    const auto parsed = cursiv::test::expectCleanParse(
        *parser, text, file.path().filename().string());

    CHECK(cursiv::ast_cast<a::Query>(parsed.value));
  }
  const auto implicit =
      parser->parse("\"jakarta apache\" jakarta", cursiv::kNoCancel);
  const auto* iq = cursiv::ast_cast<a::Query>(implicit.value);
  CHECK(iq && iq->clauses.size() == 2);
  if (iq && iq->clauses.size() == 2) {
    const auto* first = cursiv::ast_cast<a::Term>(iq->clauses[0]->value);
    const auto* quoted =
        first ? cursiv::ast_cast<a::QuotedTerm>(first->primary) : nullptr;
    CHECK(quoted && lucene::quoted_value(*quoted).text == "jakarta apache");
  }
  const auto conjunction = parser->parse("a OR b AND c", cursiv::kNoCancel);
  const auto* cq = cursiv::ast_cast<a::Query>(conjunction.value);
  CHECK(cq && cq->clauses.size() == 3);
  if (cq && cq->clauses.size() == 3) {
    CHECK(cq->clauses[0]->conjunction == a::Conjunction::none);
    CHECK(cq->clauses[1]->conjunction == a::Conjunction::logical_or);
    CHECK(cq->clauses[2]->conjunction == a::Conjunction::logical_and);
  }
  const auto modifiers =
      parser->parse("+jakarta NOT lucene", cursiv::kNoCancel);
  const auto* mq = cursiv::ast_cast<a::Query>(modifiers.value);
  CHECK(mq && mq->clauses.size() == 2);
  if (mq && mq->clauses.size() == 2) {
    CHECK(mq->clauses[0]->modifier == a::Modifier::require);
    CHECK(mq->clauses[1]->modifier == a::Modifier::negate);
  }
  const auto fields =
      parser->parse("title:\"The Right Way\" AND text:go", cursiv::kNoCancel);
  const auto* fq = cursiv::ast_cast<a::Query>(fields.value);
  CHECK(fq && fq->clauses.size() == 2);
  if (fq && fq->clauses.size() == 2)
    CHECK(fq->clauses[0]->field == "title" && fq->clauses[1]->field == "text");
  const auto group =
      parser->parse("title:(+return +\"pink panther\")", cursiv::kNoCancel);
  const auto* gq = cursiv::ast_cast<a::Query>(group.value);
  const auto* g = gq && !gq->clauses.empty()
                      ? cursiv::ast_cast<a::GroupingExpr>(gq->clauses[0]->value)
                      : nullptr;
  CHECK(g && g->query && g->query->clauses.size() == 2);
  if (g && g->query && g->query->clauses.size() == 2)
    CHECK(g->query->clauses[0]->modifier == a::Modifier::require &&
          g->query->clauses[1]->modifier == a::Modifier::require);
  const auto suffix = parser->parse("roam~0.8^2", cursiv::kNoCancel);
  const auto* sq = cursiv::ast_cast<a::Query>(suffix.value);
  const auto* st = sq && !sq->clauses.empty()
                       ? cursiv::ast_cast<a::Term>(sq->clauses[0]->value)
                       : nullptr;
  CHECK(st && st->suffixes.size() == 2);
  if (st && st->suffixes.size() == 2)
    CHECK(st->suffixes[0]->raw == "~0.8" && st->suffixes[1]->raw == "^2");
  for (const auto text : {R"(foo\*)", "foo*"}) {
    const auto result = parser->parse(text, cursiv::kNoCancel);
    const auto* q = cursiv::ast_cast<a::Query>(result.value);
    const auto* t = q && !q->clauses.empty()
                        ? cursiv::ast_cast<a::Term>(q->clauses[0]->value)
                        : nullptr;
    const auto* word = t ? cursiv::ast_cast<a::WordTerm>(t->primary) : nullptr;

    CHECK(word && word->raw == text);
  }
  for (const auto op : {"=", "<", "<=", ">", ">="}) {
    const std::string source = std::string("age") + op + "18";
    const auto result = cursiv::test::expectCleanParse(*parser, source);
    const auto* q = cursiv::ast_cast<a::Query>(result.value);

    CHECK(q && q->clauses.size() == 1);
    if (q && q->clauses.size() == 1)
      CHECK(q->clauses[0]->field == "age" &&
            q->clauses[0]->fieldOperator == op && q->clauses[0]->value);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser, "title:fn:maxwidth(5 fn:atLeast(2 quick brown fox))");
    const auto* q = cursiv::ast_cast<a::Query>(result.value);
    const auto* outer =
        q && q->clauses.size() == 1
            ? cursiv::ast_cast<a::IntervalExpr>(q->clauses[0]->value)
            : nullptr;
    const auto* number =
        outer && outer->arguments.size() == 2
            ? cursiv::ast_cast<a::WordTerm>(outer->arguments[0])
            : nullptr;
    const auto* inner =
        outer && outer->arguments.size() == 2
            ? cursiv::ast_cast<a::IntervalExpr>(outer->arguments[1])
            : nullptr;

    CHECK(q && q->clauses[0]->field == "title" && outer &&
          outer->function == "maxwidth" && number && number->raw == "5" &&
          inner && inner->function == "atLeast" &&
          inner->arguments.size() == 4);
  }
  {
    const auto result = cursiv::test::expectCleanParse(*parser, "(a b c)@2");
    const auto* q = cursiv::ast_cast<a::Query>(result.value);
    const auto* group =
        q && q->clauses.size() == 1
            ? cursiv::ast_cast<a::GroupingExpr>(q->clauses[0]->value)
            : nullptr;

    CHECK(group && group->minimumShouldMatch == "2");
  }
  {
    const auto result = cursiv::test::expectCleanParse(*parser, "foo~bar");
    const auto* q = cursiv::ast_cast<a::Query>(result.value);

    CHECK(q && q->clauses.size() == 2);
    const auto spaced = cursiv::test::expectCleanParse(*parser, "foo ~ 2 ^ 3");
    const auto* sq = cursiv::ast_cast<a::Query>(spaced.value);
    const auto* term = sq && sq->clauses.size() == 1
                           ? cursiv::ast_cast<a::Term>(sq->clauses[0]->value)
                           : nullptr;

    CHECK(term && term->suffixes.size() == 2 &&
          term->suffixes[0]->raw == "~2" && term->suffixes[1]->raw == "^3");
  }
  for (const auto source : {"3M:value",
                            "a*:value",
                            "*:value",
                            "field=(a OR b)",
                            "! a",
                            "fn:ordered(quick brown fox)",
                            "fn:unordered(a b)",
                            "fn:phrase(a b)",
                            "fn:or(a b)",
                            "fn:maxGaps(2 a)",
                            "fn:before(a b)",
                            "fn:after(a b)",
                            "fn:unorderedNoOverlaps(a b)",
                            "fn:containing(a b)",
                            "fn:notContaining(a b)",
                            "fn:containedBy(a b)",
                            "fn:notContainedBy(a b)",
                            "fn:within(a 2 b)",
                            "fn:notWithin(a 2 b)",
                            "fn:overlapping(a b)",
                            "fn:nonOverlapping(a b)",
                            "fn:extend(a 2 3)",
                            "fn:wildcard(a*)",
                            "fn:wildcard(a* 10)",
                            "fn:fuzzyTerm(test)",
                            "fn:fuzzyTerm(test 2 10)"}) {
    const auto validated =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validated.diagnostics.empty());
  }
  for (const auto source :
       {"123:value", "a@b", "x^1abc", "fn:unknown(a)", "fn:ordered()",
        "fn:before(a)", "fn:maxWidth(2 a b)", "fn:ordered(a b)^2"}) {
    const auto result = parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto source :
       {"foo^2~1", "foo^2^3", "/x/~2", "[a TO b]~2", "\"x\"~1.5", "\"x\"~",
        "(a b)@1.5", "fn:maxWidth(1.5 a)", "fn:within(a 2147483648 b)"}) {
    const auto validated =
        cursiv::test::validationHelper(language.language, source);
    CHECK(!validated.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("lucene_grammar_test");
}
