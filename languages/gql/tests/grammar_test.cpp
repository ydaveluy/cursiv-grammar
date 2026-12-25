// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a Program at the top. One
// document is also read back field by field, since a structural pass alone
// would not catch a converter that silently returns the wrong value.

#include <filesystem>
#include <string>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "gql/CoreServices.hpp"
#include "gql/ast.hpp"
#include "native_regressions.hpp"

namespace {

namespace fs = std::filesystem;

void check_match_with_path(const auto& language, const fs::path& dir) {
  const fs::path path = dir / "example" / "03_match_with_path.gql";
  const std::string text = cursiv::test::readFile(path.string());
  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, path.filename().string());

  const auto* const root = result.valueAs<gql::ast::Program>();
  REQUIRE(root != nullptr);
  const auto& program = *root;
  REQUIRE(program.procedure != nullptr);
  REQUIRE(program.procedure->body->statements.size() == 1);

  const gql::ast::Statement* const stmt =
      program.procedure->body->statements[0];
  REQUIRE(stmt != nullptr);
  REQUIRE(stmt->type == &cursiv::kAstTypeTag<gql::ast::CompositeQuery>);
  const auto& composite = *static_cast<const gql::ast::CompositeQuery*>(stmt);
  CHECK(composite.operations.empty());
  REQUIRE(composite.first != nullptr);
  REQUIRE(composite.first->type ==
          &cursiv::kAstTypeTag<gql::ast::LinearStatement>);
  const auto& linear =
      *static_cast<const gql::ast::LinearStatement*>(composite.first);
  REQUIRE(linear.simples.size() == 1);
  const gql::ast::SimpleStatement* const simple = linear.simples[0];
  REQUIRE(simple != nullptr);
  REQUIRE(simple->type == &cursiv::kAstTypeTag<gql::ast::MatchStmt>);
  const auto& match = *static_cast<const gql::ast::MatchStmt*>(simple);
  REQUIRE(match.pattern != nullptr);
  REQUIRE(match.pattern->paths.size() == 1);

  REQUIRE(linear.result != nullptr);
  REQUIRE(linear.result->items.size() == 3);
  REQUIRE(linear.result->items[0]->value != nullptr);
  REQUIRE(linear.result->items[0]->value->type ==
          &cursiv::kAstTypeTag<gql::ast::PropertyRef>);
  const auto& propRef = *static_cast<const gql::ast::PropertyRef*>(
      linear.result->items[0]->value);
  CHECK(propRef.property == "name");
}

// `||` is left-associative (ISO/IEC 39075's `<character string
// concatenation>` recurses on its left operand, the same shape as `<term>`):
// `'a' || 'b' || 'c'` is `('a' || 'b') || 'c'`.
void check_concat_left_assoc(const auto& language) {
  const std::string text = "MATCH (n)\nRETURN 'a' || 'b' || 'c'\n";
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  const auto& program = *static_cast<const gql::ast::Program*>(result.value);
  const auto& linear = *static_cast<const gql::ast::LinearStatement*>(
      static_cast<const gql::ast::CompositeQuery*>(
          program.procedure->body->statements[0])
          ->first);
  REQUIRE(linear.result != nullptr);
  REQUIRE(linear.result->items.size() == 1);

  const gql::ast::Expr* const value = linear.result->items[0]->value;
  REQUIRE(value != nullptr);
  REQUIRE(value->type == &cursiv::kAstTypeTag<gql::ast::BinaryExpr>);
  const auto& outer = *static_cast<const gql::ast::BinaryExpr*>(value);
  CHECK(outer.op == gql::ast::BinOp::concat);

  REQUIRE(outer.left != nullptr);
  REQUIRE(outer.left->type == &cursiv::kAstTypeTag<gql::ast::BinaryExpr>);
  const auto& inner = *static_cast<const gql::ast::BinaryExpr*>(outer.left);
  CHECK(inner.op == gql::ast::BinOp::concat);
  REQUIRE(outer.right != nullptr);
  CHECK(outer.right->type != &cursiv::kAstTypeTag<gql::ast::BinaryExpr>);
}

// Postfix LIST/ARRAY wraps the preceding type, retaining each level's
// nullability, size and parent links, including inside prefix/union types.
void check_postfix_types(const auto& language) {
  for (const auto& [type, expected] :
       {std::pair{"INT LIST ARRAY[2] NOT NULL", "postfix[2]!<postfix<INT>>"},
        std::pair{"INT NOT NULL LIST[3] NOT NULL ARRAY",
                  "postfix<postfix[3]!<INT!>>"},
        std::pair{"LIST<INT LIST> ARRAY", "postfix<LIST<postfix<INT>>>"},
        std::pair{"ANY VALUE<INT LIST | STRING> LIST",
                  "postfix<ANY<postfix<INT>,STRING>>"},
        std::pair{"ARRAY<LIST<INT>> LIST[4] ARRAY[2] NOT NULL",
                  "postfix[2]!<postfix[4]<ARRAY<LIST<INT>>>>"}}) {
    const std::string source = std::string("RETURN CAST(1 AS ") + type + ")";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const gql::ast::CastExpr* cast = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* value = cursiv::ast_cast<gql::ast::CastExpr>(node))
        cast = value;
    REQUIRE(cast);
    REQUIRE(cast->target);
    CHECK(cast->target->parent == cast);
    bool parents = true;
    const auto shape = [&](const gql::ast::TypeRef& value,
                           const auto& self) -> std::string {
      std::string text =
          value.postfixList ? "postfix" : std::string(value.name);
      for (const auto* arg : value.args) {
        const auto* number = cursiv::ast_cast<gql::ast::NumberLit>(arg);
        parents = parents && number && number->parent == &value;
        text += "[" + (number ? std::string(number->text) : "?") + "]";
      }
      if (value.notNull) text += '!';
      if (!value.params.empty()) {
        text += '<';
        for (const auto* param : value.params) {
          if (text.back() != '<') text += ',';
          parents = parents && param && param->parent == &value;
          text += param ? self(*param, self) : "?";
        }
        text += '>';
      }
      return text;
    };
    CHECK(shape(*cast->target, shape) == expected);
    CHECK(parents);
  }
}

void check_closed_element_types(const auto& language) {
  struct Case {
    const char* type;
    bool edge;
    const char* name;
  };
  for (const Case c :
       {Case{"()", false, ""},
        {"(n)", false, ""},
        {"(IS Person)", false, ""},
        {"NODE Person", false, "Person"},
        {"NODE TYPE", false, "TYPE"},  // TYPE is a non-reserved name.
        {"NODE TYPE Person (p IS Person {name STRING}) NOT NULL", false,
         "Person"},
        {"VERTEX {name STRING} AS p", false, ""},
        {"(IS S)-[IS E {weight INT}]->(IS T)", true, ""},
        {"(s)<-[IS E]-(t)", true, ""},
        {"(s)~[IS E]~(t)", true, ""},
        {"DIRECTED EDGE E CONNECTING (s TO t)", true, "E"},
        {"UNDIRECTED RELATIONSHIP LABEL E CONNECTING (s ~ t)", true, ""}}) {
    const std::string source =
        std::string("RETURN CAST(NULL AS ") + c.type + ")";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    CHECK(result.cst().text() == source);
    const gql::ast::CastExpr* cast = nullptr;
    for (const auto* node : result.nodes()) {
      REQUIRE(node == result.value || node->parent);
      if (const auto* value = cursiv::ast_cast<gql::ast::CastExpr>(node))
        cast = value;
    }
    const auto* type = cast ? cast->target : nullptr;
    const auto* element = type ? type->element : nullptr;
    REQUIRE(element);
    CHECK(type->parent == cast);
    CHECK(element->parent == type);
    CHECK(element->isEdge == c.edge);
    CHECK(element->typeName == c.name);
    CHECK(type->elements.empty());
    REQUIRE(!type->graphType);
    if (element->typeName == "Person" && !element->properties.empty()) {
      const auto* field = element->properties[0];
      CHECK(element->alias == "p");
      REQUIRE(element->labels.size() == 1);
      CHECK(element->labels[0] == "Person");
      CHECK(field->name == "name");
      CHECK(field->parent == element);
      REQUIRE(field->type);
      CHECK(field->type->name == "STRING");
      CHECK(field->type->parent == field);
      REQUIRE(type->notNull);
    }
    CHECK(!element->sourceType ||
          (element->sourceType->parent == element && element->destType &&
           element->destType->parent == element &&
           element->sourceType->labels.size() == 1 &&
           element->destType->labels.size() == 1 &&
           element->sourceType->labels[0] == "S" &&
           element->destType->labels[0] == "T"));
  }
  for (const char* type : {"NODE", "ANY NODE NOT NULL", "EDGE",
                           "ANY RELATIONSHIP", "GRAPH {(IS Person)}"}) {
    const std::string source = std::string("RETURN CAST(NULL AS ") + type + ")";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<gql::ast::CastExpr>(node);
          value && value->target->element) {
        CHECK(!"open/graph reference was classified as a closed element");
        return;
      }
    }
  }
  for (const char* type :
       {"NODE TYPE AS", "NODE (", "(IS)", "DIRECTED EDGE E CONNECTING (s)",
        "(s)-[IS E]->", "(IS Person {name})"}) {
    const std::string source = std::string("RETURN CAST(NULL AS ") + type + ")";
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

const gql::ast::SelectStmt* first_select(const cursiv::ParseResult& result) {
  const auto* const program =
      result.value != nullptr &&
              result.value->type == &cursiv::kAstTypeTag<gql::ast::Program>
          ? static_cast<const gql::ast::Program*>(result.value)
          : nullptr;
  if (program == nullptr || program->procedure == nullptr ||
      program->procedure->body->statements.size() != 1)
    return nullptr;
  const gql::ast::Statement* const stmt =
      program->procedure->body->statements[0];
  if (stmt == nullptr ||
      stmt->type != &cursiv::kAstTypeTag<gql::ast::CompositeQuery>)
    return nullptr;
  const auto& composite = *static_cast<const gql::ast::CompositeQuery*>(stmt);
  if (!composite.operations.empty() || composite.first == nullptr ||
      composite.first->type != &cursiv::kAstTypeTag<gql::ast::SelectStmt>)
    return nullptr;
  return static_cast<const gql::ast::SelectStmt*>(composite.first);
}

// A SELECT carries a `page` only when it writes ORDER BY, OFFSET or LIMIT.
void check_select_page(const auto& language) {
  const std::string bare = "SELECT n.name FROM { MATCH (n) RETURN n }";
  const std::string paged =
      "SELECT n.name FROM { MATCH (n) RETURN n } ORDER BY n.name LIMIT 3";
  const cursiv::ParseResult bare_result =
      cursiv::test::expectCleanParse(*language.language.parser, bare);
  const cursiv::ParseResult paged_result =
      cursiv::test::expectCleanParse(*language.language.parser, paged);

  const gql::ast::SelectStmt* const bare_select = first_select(bare_result);
  const gql::ast::SelectStmt* const paged_select = first_select(paged_result);
  REQUIRE(bare_select != nullptr);
  REQUIRE(paged_select != nullptr);
  REQUIRE(bare_select->page == nullptr);
  REQUIRE(paged_select->page != nullptr);
  REQUIRE(paged_select->page->orderBy.size() == 1);
  CHECK(paged_select->page->limit != nullptr);
}

// An edge written without brackets is the abbreviated one, and only it.
void check_edge_abbreviation(const auto& language) {
  const std::string text = "MATCH (a)->(b)-[e]->(c)\nRETURN a\n";
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  int abbreviated = 0;
  int bracketed = 0;
  for (const auto* node : result.nodes()) {
    const auto* const edge = cursiv::ast_cast<gql::ast::EdgePattern>(node);
    if (edge == nullptr) continue;
    if (edge->abbreviated) {
      CHECK(edge->openMark == "->");
      CHECK(edge->closeMark.empty());
      REQUIRE(edge->filler == nullptr);
      ++abbreviated;
    } else {
      ++bracketed;
    }
  }
  CHECK(abbreviated == 1);
  CHECK(bracketed == 1);
}

void check_coverage(const auto& language, const fs::path& dir) {
  const fs::path path = fs::path(dir) / "coverage.gql";
  const std::string text = cursiv::test::readFile(path.string());
  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, path.filename().string());

  CHECK(result.value->type == &cursiv::kAstTypeTag<gql::ast::Program>);
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<gql::GqlCoreServices, gql::GqlSharedCoreServices,
                               gql::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "RETURN CASE 1 WHEN IS NOT NULL THEN 2 ELSE 3 END AS x");

    bool predicate = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* w = cursiv::ast_cast<gql::ast::WhenOperand>(node))
        predicate = predicate || (w->partialOp == "IS" && w->negated &&
                                  w->predicate == "NULL");
    }
    REQUIRE(predicate);
    const auto compound = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "RETURN 1 AS x UNION ALL RETURN 2 AS x UNION DISTINCT RETURN 3 AS x "
        "UNION RETURN 4 AS x");

    bool quantifiers = false;
    for (const auto* node : compound.nodes()) {
      if (const auto* q = cursiv::ast_cast<gql::ast::CompositeQuery>(node))
        quantifiers =
            quantifiers ||
            (q->first && q->operations.size() == 3 &&
             q->operations[0]->op == "UNION" &&
             q->operations[0]->quantifier == "ALL" && q->operations[0]->right &&
             q->operations[1]->quantifier == "DISTINCT" &&
             q->operations[1]->right && q->operations[2]->quantifier.empty() &&
             q->operations[2]->right);
    }
    CHECK(quantifiers);
  }

  const auto language =
      cursiv::createLanguage<gql::GqlCoreServices, gql::GqlSharedCoreServices,
                             gql::install_core_module>();

  gql_native_regressions::run(*language.language.parser);

  const fs::path dir = CURSIV_EXAMPLE_DIR;

  int count = 0;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(dir / "example")) {
    if (!entry.is_regular_file() || entry.path().extension() != ".gql")
      continue;
    ++count;

    const std::string text = cursiv::test::readFile(entry.path().string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const auto* const root = result.valueAs<gql::ast::Program>();
    CHECK(root != nullptr);
  }

  REQUIRE(count != 0);

  check_match_with_path(language, dir);
  check_select_page(language);
  check_postfix_types(language);
  check_closed_element_types(language);
  check_edge_abbreviation(language);
  check_coverage(language, CURSIV_TEST_DIR);
  check_concat_left_assoc(language);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("gql_grammar_test");
}
