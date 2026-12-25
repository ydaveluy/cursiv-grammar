

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cypher/CoreServices.hpp"
#include "cypher/ast.hpp"
#include "legacy_clauses.hpp"
// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a Script at the top. One
// document is also read back field by field, since a structural pass alone
// would not catch a converter that silently returns the wrong value. A few
// documents under `tests/` cover constructs the upstream corpus does not
// reach.

#include <filesystem>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace fs = std::filesystem;

template <class T>
T* as(cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<T*>(n)
             : nullptr;
}

// `match1.cypher`: a MATCH, a WHERE that reads a property and a parameter,
// a RETURN with two property projections. Read back field by field to
// catch a converter that would silently return the wrong value.
void check_match1(const auto& language, const fs::path& dir) {
  const fs::path path = dir / "example" / "match1.cypher";
  const std::string text = cursiv::test::readFile(path.string());
  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, path.filename().string());

  cypher::ast::Script* const script = as<cypher::ast::Script>(result.value);
  REQUIRE(script != nullptr);
  auto* const* regular =
      std::get_if<cypher::ast::RegularQuery*>(&script->query);
  REQUIRE(regular != nullptr);
  REQUIRE(*regular != nullptr);
  cypher::ast::SingleQuery* const single = (*regular)->first;
  REQUIRE(single != nullptr);
  REQUIRE(single->parts.size() == 1);
  cypher::ast::QueryPart* const part = single->parts[0];
  REQUIRE(part != nullptr);
  REQUIRE(part->statements.size() == 1);
  auto* const* match =
      std::get_if<cypher::ast::MatchClause*>(&part->statements[0]);
  REQUIRE(match != nullptr);
  REQUIRE(*match != nullptr);
  cypher::ast::MatchClause* const m = *match;
  REQUIRE(m->pattern != nullptr);
  REQUIRE(m->pattern->parts.size() == 1);
  cypher::ast::PatternElem* const elem = m->pattern->parts[0]->elem;
  auto* const simple = as<cypher::ast::SimplePatternElem>(elem);
  REQUIRE(simple != nullptr);
  REQUIRE(simple->first != nullptr);
  CHECK(simple->first->variable == "node1");
  REQUIRE(simple->first->labels.size() == 1);
  CHECK(simple->first->labels[0] == "Label1");

  auto* const cmp = as<cypher::ast::ComparisonChain>(m->where_);
  REQUIRE(cmp != nullptr);
  REQUIRE(cmp->operators.size() == 1);
  CHECK(cmp->operators[0] == cypher::ast::Operator::equal);
  auto* const prop = as<cypher::ast::PropertyExpr>(cmp->operands[0]);
  REQUIRE(prop != nullptr);
  CHECK(prop->property == "propertyA");
  auto* const param = as<cypher::ast::ParamRef>(cmp->operands[1]);
  REQUIRE(param != nullptr);
  CHECK(param->name == "value");

  REQUIRE(part->ret != nullptr);
  REQUIRE(part->ret->body != nullptr);
  REQUIRE(part->ret->body->items.size() == 2);
  auto* const item0 =
      as<cypher::ast::PropertyExpr>(part->ret->body->items[0]->value);
  REQUIRE(item0 != nullptr);
  CHECK(item0->property == "propertyA");
}

// Escape decoding, hex/octal number spellings, and the has-labels form of
// an expression: custom converter code the "parses clean" sweep alone would
// not catch if it silently returned the wrong value.
void check_literals(const auto& language) {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      *language.language.parser,
      "RETURN \"a\\nb\\101c\\u0041\", 0x1A, 0o17, n:Person");

  cypher::ast::Script* const script = as<cypher::ast::Script>(r.value);
  auto* const* regular =
      script != nullptr
          ? std::get_if<cypher::ast::RegularQuery*>(&script->query)
          : nullptr;
  cypher::ast::QueryPart* const part =
      (regular != nullptr && *regular != nullptr &&
       (*regular)->first != nullptr && (*regular)->first->parts.size() == 1)
          ? (*regular)->first->parts[0]
          : nullptr;
  REQUIRE(part != nullptr);
  REQUIRE(part->ret != nullptr);
  REQUIRE(part->ret->body != nullptr);
  REQUIRE(part->ret->body->items.size() == 4);

  auto* const str =
      as<cypher::ast::StringLit>(part->ret->body->items[0]->value);
  REQUIRE(str != nullptr);
  CHECK(str->value == "a\nbAcA");
  auto* const hex =
      as<cypher::ast::NumberLit>(part->ret->body->items[1]->value);
  REQUIRE(hex != nullptr);
  CHECK(hex->text == "0x1A");
  auto* const oct =
      as<cypher::ast::NumberLit>(part->ret->body->items[2]->value);
  REQUIRE(oct != nullptr);
  CHECK(oct->text == "0o17");
  auto* const labels =
      as<cypher::ast::HasLabelsExpr>(part->ret->body->items[3]->value);
  REQUIRE(labels != nullptr);
  REQUIRE(labels->labels.size() == 1);
  CHECK(labels->labels[0] == "Person");
}

// `^` is right-associative (Neo4j Cypher Manual, "Mathematical operators":
// unary +/- and `^` run right to left, `*`/`/`/`%` and `+`/`-` left to
// right). `2^3^2` must build `2^(3^2)`, not `(2^3)^2`.
void check_power_right_assoc(const auto& language) {
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(*language.language.parser, "RETURN 2^3^2");

  cypher::ast::Script* const script = as<cypher::ast::Script>(r.value);
  auto* const* regular =
      script != nullptr
          ? std::get_if<cypher::ast::RegularQuery*>(&script->query)
          : nullptr;
  cypher::ast::QueryPart* const part =
      (regular != nullptr && *regular != nullptr &&
       (*regular)->first != nullptr && (*regular)->first->parts.size() == 1)
          ? (*regular)->first->parts[0]
          : nullptr;
  REQUIRE(part != nullptr);
  REQUIRE(part->ret != nullptr);
  REQUIRE(part->ret->body != nullptr);
  REQUIRE(part->ret->body->items.size() == 1);

  auto* const outer =
      as<cypher::ast::BinaryExpr>(part->ret->body->items[0]->value);
  REQUIRE(outer != nullptr);
  CHECK(outer->op == cypher::ast::Operator::power);
  auto* const left = as<cypher::ast::NumberLit>(outer->left);
  REQUIRE(left != nullptr);
  CHECK(left->text == "2");
  auto* const inner = as<cypher::ast::BinaryExpr>(outer->right);
  REQUIRE(inner != nullptr);
  CHECK(inner->op == cypher::ast::Operator::power);
  auto* const innerLeft = as<cypher::ast::NumberLit>(inner->left);
  auto* const innerRight = as<cypher::ast::NumberLit>(inner->right);
  REQUIRE(innerLeft != nullptr);
  CHECK(innerLeft->text == "3");
  REQUIRE(innerRight != nullptr);
  CHECK(innerRight->text == "2");
}

void check_one(const cursiv::Parser& parser, const fs::path& path) {
  const std::string text = cursiv::test::readFile(path.string());
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(parser, text, path.filename().string());

  const auto* const root = result.valueAs<cypher::ast::Script>();
  CHECK(root != nullptr);
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<cypher::CypherCoreServices,
                                               cypher::CypherSharedCoreServices,
                                               cypher::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "RETURN 1 < 2 < 3, (1 < 2) < 3");

    const auto* script = r.valueAs<cypher::ast::Script>();
    REQUIRE(script);
    const auto* query = std::get_if<cypher::ast::RegularQuery*>(&script->query);
    REQUIRE(query);
    REQUIRE(*query);
    REQUIRE((*query)->first);
    REQUIRE(!(*query)->first->parts.empty());
    const auto* body = (*query)->first->parts[0]->ret->body;
    REQUIRE(body);
    REQUIRE(body->items.size() == 2);
    const auto* chain =
        cursiv::ast_cast<cypher::ast::ComparisonChain>(body->items[0]->value);
    const auto* grouped =
        cursiv::ast_cast<cypher::ast::ComparisonChain>(body->items[1]->value);
    REQUIRE(chain);
    REQUIRE(chain->operands.size() == 3);
    REQUIRE(chain->operators.size() == 2);
    REQUIRE(grouped);
    REQUIRE(grouped->operands.size() == 2);
    CHECK(cursiv::ast_cast<cypher::ast::GroupExpr>(grouped->operands[0]));
  }
  // A call alone, whose parentheses may be left out, and a call in a query.
  for (const std::string_view tail : {"", " RETURN d"}) {
    const std::string source =
        "CALL a.b(1, c) YIELD c AS d, e WHERE e > 1" + std::string(tail);
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const cypher::ast::ProcedureCall* call = nullptr;
    for (const auto* node : r.nodes()) {
      if (const auto* value =
              cursiv::ast_cast<cypher::ast::ProcedureCall>(node))
        call = value;
    }
    REQUIRE(call);
    CHECK((cursiv::ast_cast<cypher::ast::StandaloneCall>(call) != nullptr) ==
          tail.empty());
    CHECK(call->name == "a.b");
    CHECK(call->args.size() == 2);
    REQUIRE(call->yieldItems.size() == 2);
    CHECK(call->yieldItems[0]->name == "c");
    CHECK(call->yieldItems[0]->alias == "d");
    CHECK(call->where_ != nullptr);
  }
  for (const std::string_view source : {"CALL a", "CALL a YIELD *"}) {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* script = r.valueAs<cypher::ast::Script>();
    REQUIRE(script);
    const auto* call =
        std::get_if<cypher::ast::StandaloneCall*>(&script->query);
    REQUIRE(call);
    CHECK((*call)->yieldAll == (source != "CALL a"));
  }
  // A part ends with WITH, with RETURN or with its last update.
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "MATCH (n) CREATE (m) SET m.a = 1 WITH n MERGE (o) RETURN o "
        "UNION CREATE (p)");
    std::vector<std::size_t> statements;
    std::vector<bool> with, ret;
    for (const auto* node : r.nodes()) {
      if (const auto* part = cursiv::ast_cast<cypher::ast::QueryPart>(node)) {
        statements.push_back(part->statements.size());
        with.push_back(part->with != nullptr);
        ret.push_back(part->ret != nullptr);
      }
    }
    CHECK(statements == std::vector<std::size_t>{3, 1, 1});
    CHECK(with == std::vector<bool>{true, false, false});
    CHECK(ret == std::vector<bool>{false, true, false});
  }
  // `shortestPath` is a pattern before `(`, and a name elsewhere.
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "MATCH shortestPath = allShortestPaths((a)-->(b)) RETURN shortestPath");
    std::size_t patterns = 0, named = 0;
    for (const auto* node : r.nodes()) {
      if (const auto* pattern =
              cursiv::ast_cast<cypher::ast::ShortestPattern>(node))
        patterns += pattern->all && pattern->inner;
      if (const auto* part = cursiv::ast_cast<cypher::ast::PatternPart>(node))
        named += part->variable == "shortestPath";
    }
    CHECK(patterns == 1);
    CHECK(named == 1);
  }
  {
    cursiv::test::expectCleanParse(
        *language.language.parser,
        "MATCH (`a``b`) WHERE `a``b`.name =~ 'A.*' RETURN `a``b`");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "MATCH (`\\u0061`) RETURN `a`");
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<cypher::CypherCoreServices,
                                               cypher::CypherSharedCoreServices,
                                               cypher::install_core_module>();
  cypher_legacy::run(language.language);
  {
    const std::string source = R"cypher(MATCH (a€)−−〉(b)
SET a€ = {name: 'x'}
RETURN [{items: [{name: 'x'}]}][0].items[0].name,
       '\U0001F600', '\uD83D\uDE00', 'line
text', 'a' IN ['a'] IS NOT NULL
)cypher";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    bool selector = false, arrow = false, identifier = false, multiline = false,
         predicateChain = false, setVariable = false;
    std::size_t emoji = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* property =
              cursiv::ast_cast<cypher::ast::PropertyExpr>(node))
        selector |= property->property == "name" &&
                    cursiv::ast_cast<cypher::ast::IndexExpr>(property->object);
      if (const auto* relation =
              cursiv::ast_cast<cypher::ast::RelationshipPattern>(node))
        arrow |= relation->pointsRight && !relation->pointsLeft;
      if (const auto* pattern =
              cursiv::ast_cast<cypher::ast::NodePattern>(node))
        identifier |= pattern->variable == "a€";
      if (const auto* set = cursiv::ast_cast<cypher::ast::SetVariable>(node))
        setVariable |= set->symbol == "a€" &&
                       cursiv::ast_cast<cypher::ast::MapLit>(set->value);
      if (const auto* text = cursiv::ast_cast<cypher::ast::StringLit>(node)) {
        emoji += text->value == "\xf0\x9f\x98\x80";
        multiline |= text->value == "line\ntext";
      }
      if (const auto* isNull =
              cursiv::ast_cast<cypher::ast::IsNullExpr>(node)) {
        const auto* in =
            cursiv::ast_cast<cypher::ast::BinaryExpr>(isNull->operand);
        predicateChain |=
            isNull->negated && in && in->op == cypher::ast::Operator::in_;
      }
    }
    REQUIRE(selector);
    REQUIRE(arrow);
    REQUIRE(identifier);
    REQUIRE(multiline);
    REQUIRE(predicateChain);
    REQUIRE(setVariable);
    CHECK(emoji == 2);
  }
  // ASCII arrows share literal tokens with comparisons in expression
  // states. They must retain their pattern role in comprehensions too.
  for (const std::string_view source :
       {"RETURN [(a)-->()WHERE a:Label|55 + a.prop]",
        "RETURN [p = (a)-->()WHERE a:Label|55 + a.prop]",
        "RETURN [p = (a)-->(b) WHERE b.age > 0 | p]", "RETURN [(a)-->() | a]",
        "RETURN [(a)-->() WHERE true | a]",
        "RETURN [(a)-->() WHERE a:Label | a]", "RETURN [(a)<--(b) | b]",
        "RETURN [(a)⟨‐‐(b) | b]"}) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const cypher::ast::PatternComprehensionExpr* comprehension = nullptr;
    for (const auto* node : result.nodes()) {
      if (const auto* value =
              cursiv::ast_cast<cypher::ast::PatternComprehensionExpr>(node))
        comprehension = value;
    }

    REQUIRE(comprehension);
    REQUIRE(comprehension->pattern);
    REQUIRE(comprehension->projection);
    CHECK(bool(comprehension->where_) ==
          (source.find("WHERE") != std::string_view::npos));
  }

  const fs::path dir = CURSIV_EXAMPLE_DIR;

  int count = 0;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(dir / "example")) {
    if (!entry.is_regular_file() || entry.path().extension() != ".cypher")
      continue;
    ++count;
    check_one(*language.language.parser, entry.path());
  }
  REQUIRE(count != 0);

  check_match1(language, dir);
  check_literals(language);
  check_power_right_assoc(language);

  const fs::path testDir = CURSIV_TEST_DIR;
  for (const char* name :
       {"coverage.cypher", "coverage_qpp.cypher", "coverage_call.cypher",
        "coverage_call_star.cypher", "coverage_call_bare.cypher"})
    check_one(*language.language.parser, testDir / name);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("cypher_grammar_test");
}
