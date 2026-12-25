// The smoke test of the language: every document under tests/ and the example
// parse clean, and module.atl is read back for real field values.

#include <iterator>
#include <string>
#include <tuple>

#include "assignment_regressions.hpp"
#include "atl/CoreServices.hpp"
#include "atl/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "drop_reverse.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<atl::AtlCoreServices, atl::AtlSharedCoreServices,
                             atl::install_core_module>();
  atl_assignment_regressions::run(*language.language.parser);
  atl_drop_reverse::run(language.language);
  // An absent else and an explicit empty else have distinct source syntax.
  for (const auto& test :
       {std::tuple{"if (true) {}", false, 0u, 0u},
        std::tuple{"if (true) {} else {}", true, 0u, 0u},
        std::tuple{"if (true) {} else 1;", true, 0u, 1u},
        std::tuple{"if (true) 1; else 2;", true, 1u, 1u},
        std::tuple{"if (true) { if (false) {} else {} }", false, 1u, 0u}}) {
    const auto& [body, hasElse, thenSize, elseSize] = test;
    const std::string source =
        std::string("module M; create OUT:M from IN:M; rule R { ") +
        "from s:IN!A to t:OUT!B do { " + body + " } }";
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* module = cursiv::ast_cast<atl::ast::Module>(parsed.value);
    const auto* rule =
        module && module->elements.size() == 1
            ? cursiv::ast_cast<atl::ast::MatchedRule>(module->elements[0])
            : nullptr;
    const auto* block = rule ? rule->action : nullptr;
    const auto* branch =
        block && block->statements.size() == 1
            ? cursiv::ast_cast<atl::ast::IfStmt>(block->statements[0])
            : nullptr;

    REQUIRE(branch);
    CHECK(branch->hasElse == hasElse);
    REQUIRE(branch->thenStmts.size() == thenSize);
    REQUIRE(branch->elseStmts.size() == elseSize);
    CHECK(branch->parent == block);
    REQUIRE(branch->cond);
    CHECK(branch->cond->parent == branch);
    for (const auto* child : branch->thenStmts) CHECK(child->parent == branch);
    for (const auto* child : branch->elseStmts) CHECK(child->parent == branch);
    if (const auto* nested = thenSize == 1 ? cursiv::ast_cast<atl::ast::IfStmt>(
                                                 branch->thenStmts[0])
                                           : nullptr) {
      REQUIRE(nested->hasElse);
      CHECK(nested->elseStmts.empty());
    }
  }
  for (const char* text :
       {"module M; create OUT:M from IN:M; uses Utils;",
        "library L; uses Utils; uses Other;", "query Q = 1; uses Utils;"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "query Q = 00012;");
    const auto* q = result.valueAs<atl::ast::Query>();
    const auto* i = q ? cursiv::ast_cast<atl::ast::IntLit>(q->body) : nullptr;

    REQUIRE(i);
    CHECK(i->value == 12);
  }
  for (const char* literal : {"1e999", "1e-999"}) {
    const std::string source = std::string("query Q = ") + literal + ";";
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(result.accepted);
    CHECK(!result.cst().recovered());
    CHECK(!result.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "query Q = 1.25d;");
    const auto* query = result.valueAs<atl::ast::Query>();
    const auto* value =
        query ? cursiv::ast_cast<atl::ast::FloatLit>(query->body) : nullptr;

    REQUIRE(value);
    CHECK(value->value == 1.25);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "module M; create OUT: M from IN: M; lazy unique rule R { from x : "
        "IN!A to y : OUT!B }");

    const atl::ast::MatchedRule* declaration = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* value = cursiv::ast_cast<atl::ast::MatchedRule>(node))
        declaration = value;
    REQUIRE(declaration);
    REQUIRE(declaration->modifiers.size() == 2);
    const auto invalid =
        cursiv::test::validationHelper(language.language,
                                       "module M; create OUT: M from IN: M; "
                                       "lazy lazy rule R { from x : IN!A }");
    CHECK(invalid.diagnostics.size() == 1);
  }

  const char* const docs[] = {
      CURSIV_TEST_DIR "/module.atl",         //
      CURSIV_TEST_DIR "/library.atl",        //
      CURSIV_TEST_DIR "/query.atl",          //
      CURSIV_TEST_DIR "/chained_calls.atl",  //
      CURSIV_EXAMPLE_DIR "/figma2react.atl",
  };

  // The texts must outlive every read of the parsed trees below: every
  // string_view in a CST/AST points into them.
  std::string texts[std::size(docs)];
  for (std::size_t i = 0; i < std::size(docs); ++i)
    texts[i] = cursiv::test::readFile(docs[i]);

  for (std::size_t i = 0; i < std::size(docs); ++i) {
    REQUIRE(!texts[i].empty());

    cursiv::test::expectCleanParse(*language.language.parser, texts[i]);
  }

  // module.atl: check the module header and a matched rule's shape.
  const cursiv::ParseResult moduleResult =
      language.language.parser->parse(texts[0], cursiv::kNoCancel);
  const auto* const root = moduleResult.valueAs<atl::ast::Module>();
  REQUIRE(root != nullptr);

  const auto& module = *root;
  CHECK(module.name == "Families2Persons");
  REQUIRE(module.targetModels.size() == 2);
  REQUIRE(module.sourceModels.size() == 2);
  CHECK(module.targetModels[0]->alias == "OUT");
  CHECK(module.targetModels[0]->modelName == "Persons");
  CHECK(module.mode == "from");
  REQUIRE(module.uses.size() == 1);
  CHECK(module.uses[0] == "Utils");

  const atl::ast::MatchedRule* man = nullptr;
  const atl::ast::CalledRule* main = nullptr;
  for (const atl::ast::ModuleElement* const elem : module.elements) {
    if (elem->type == &cursiv::kAstTypeTag<atl::ast::MatchedRule>) {
      const auto& rule = *static_cast<const atl::ast::MatchedRule*>(elem);
      if (rule.name == "Man") man = &rule;
    } else if (elem->type == &cursiv::kAstTypeTag<atl::ast::CalledRule>) {
      const auto& rule = *static_cast<const atl::ast::CalledRule*>(elem);
      if (rule.name == "Main") main = &rule;
    }
  }
  REQUIRE(man != nullptr);
  REQUIRE(man->inPattern != nullptr);
  REQUIRE(man->inPattern->elements.size() == 1);
  REQUIRE(man->inPattern->elements[0]->inModels.size() == 2);
  REQUIRE(man->outPattern != nullptr);
  REQUIRE(man->outPattern->elements.size() == 1);
  CHECK(man->outPattern->elements[0]->name == "t");
  REQUIRE(man->action != nullptr);
  REQUIRE(man->action->statements.size() == 2);

  REQUIRE(main != nullptr);
  REQUIRE(main->isEntrypoint);
  REQUIRE(main->params.size() == 1);
  REQUIRE(main->variables.size() == 2);

  // Both native ATL TCS frontends share comparison priority 4 and boolean
  // priority 5; all operators at a priority associate to the left.
  const struct {
    const char* text;
    const char* rootOp;
  } precedenceProbes[] = {
      {"query Q = 1 = 2 < 3;", "<"},
      {"query Q = true or false and true;", "and"},
      {"query Q = true xor false or true;", "or"},
      {"query Q = true implies false xor true;", "xor"},
      {"query Q = true and false and true;", "and"},
  };
  for (const auto& probe : precedenceProbes) {
    const std::string text = probe.text;
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);

    REQUIRE(result.value->type == &cursiv::kAstTypeTag<atl::ast::Query>);
    const auto& query = *static_cast<const atl::ast::Query*>(result.value);
    REQUIRE(query.body != nullptr);
    REQUIRE(query.body->type == &cursiv::kAstTypeTag<atl::ast::BinaryExpr>);
    const auto& root = *static_cast<const atl::ast::BinaryExpr*>(query.body);
    CHECK(root.op == probe.rootOp);
    CHECK(cursiv::ast_cast<atl::ast::BinaryExpr>(root.left));
  }

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "module M; create OUT:M from IN:M; abstract lazy rule R { from s:IN!A "
        "}");
    const atl::ast::MatchedRule* matched = nullptr;
    for (const auto* node : parsed.nodes())
      if (const auto* value = cursiv::ast_cast<atl::ast::MatchedRule>(node))
        matched = value;

    REQUIRE(matched);
    REQUIRE(matched->modifiers.size() == 2);
    CHECK(matched->modifiers[0] == "abstract");
    CHECK(matched->modifiers[1] == "lazy");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("atl_grammar_test");
}
