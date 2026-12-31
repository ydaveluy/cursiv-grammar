#include "code_audit.hpp"
// The smoke test of the language: every corpus document parses clean, a
// document of ours exercises constructs the corpus never uses, and one
// corpus document is read back field by field to catch a converter that
// silently mismaps its value.

#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "langium/CoreServices.hpp"
#include "langium/ast.hpp"

namespace {

const char* const kExamples[] = {
    "sql.langium",
    "langium-grammar.langium",
};

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<langium::LangiumCoreServices,
                               langium::LangiumSharedCoreServices,
                               langium::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "grammar Test\nentry Model: =>\"a\" ->\"b\";\n");

    bool full = false, first = false;
    for (const auto* node : audit_result.nodes())
      if (const auto* k = cursiv::ast_cast<langium::ast::Keyword>(node)) {
        full = full || k->predicate == "=>";
        first = first || k->predicate == "->";
      }
    REQUIRE(full);
    CHECK(first);
  }

  const auto language =
      cursiv::createLanguage<langium::LangiumCoreServices,
                             langium::LangiumSharedCoreServices,
                             langium::install_core_module>();

  for (const auto source : {"grammar grammar", "type string=number", "R: true;",
                            "R<true>: 'x';", "interface I{EOF:string;}",
                            "R: \"a\\\nb\";", "terminal R: /a\\\nb/;"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "grammar ^grammar type X=string; interface I{entry:string;} R<a>: "
        "<true> 'x';");
    const auto* g = result.valueAs<langium::ast::Grammar>();
    const auto* type =
        g && g->types.size() == 1
            ? cursiv::ast_cast<langium::ast::SimpleType>(g->types[0]->type)
            : nullptr;
    const auto* rule =
        g && g->rules.size() == 1
            ? cursiv::ast_cast<langium::ast::ParserRule>(g->rules[0])
            : nullptr;
    const auto* group =
        rule ? cursiv::ast_cast<langium::ast::Group>(rule->definition)
             : nullptr;
    const auto* condition =
        group ? cursiv::ast_cast<langium::ast::BooleanLiteral>(
                    group->guardCondition)
              : nullptr;

    REQUIRE(g);
    CHECK(g->name == "grammar");
    REQUIRE(type);
    CHECK(type->primitiveType == "string");
    CHECK(type->typeRef.refText.empty());
    REQUIRE(condition);
    CHECK(condition->value);
  }
  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<langium::ast::Grammar>();
    REQUIRE(root != nullptr);

    const auto& grammar = *root;
    CHECK(!grammar.rules.empty() || !grammar.interfaces.empty() ||
          !grammar.types.empty());
  }

  // features.langium covers constructs the two corpus documents never use:
  // interface, import, the grammar/rule 'hidden(...)' clause, '&', named
  // arguments, predicated forms, and the terminal-rule EBNF shapes.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/features.langium");
    REQUIRE(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<langium::ast::Grammar>();
    CHECK(root != nullptr);
  }

  // sql.langium, read back field by field.
  const std::string sqlText =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/sql.langium");
  const cursiv::ParseResult result =
      language.language.parser->parse(sqlText, cursiv::kNoCancel);
  const auto& sql = *static_cast<const langium::ast::Grammar*>(result.value);
  CHECK(sql.name == "Sql");

  REQUIRE(!sql.rules.empty());
  const auto* firstRule =
      cursiv::ast_cast<langium::ast::ParserRule>(sql.rules[0]);
  REQUIRE(firstRule != nullptr);
  const langium::ast::ParserRule& sqlFile = *firstRule;
  CHECK(sqlFile.name == "SqlFile");
  REQUIRE(sqlFile.entry);

  bool foundCatalog = false;
  for (const auto& rule : sql.rules) {
    const auto* pr = cursiv::ast_cast<langium::ast::ParserRule>(rule);
    if (pr != nullptr && pr->name == "CatalogDefinition") {
      foundCatalog = true;
      break;
    }
  }
  REQUIRE(foundCatalog);

  REQUIRE(!sql.types.empty());
  CHECK(sql.types[0]->name == "Definition");

  // A converter readback the two corpus documents never exercise: NUMBER,
  // and a default-value BooleanLiteral written `?=`-style on an interface
  // attribute (`isOptional`).
  {
    const std::string text =
        "grammar T\ninterface X {\n a: number = 3.14\n b?: string\n}\n"
        "entry R:\n 'x'\n;\n";
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& g = *static_cast<const langium::ast::Grammar*>(r.value);
    REQUIRE(g.interfaces.size() == 1);
    const langium::ast::Interface& iface = *g.interfaces[0];
    REQUIRE(iface.attributes.size() == 2);
    const langium::ast::TypeAttribute& a = *iface.attributes[0];
    REQUIRE(!a.isOptional);
    REQUIRE(a.defaultValue != nullptr);
    REQUIRE(a.defaultValue->type ==
            &cursiv::kAstTypeTag<langium::ast::NumberLiteral>);
    const auto& num =
        *static_cast<const langium::ast::NumberLiteral*>(a.defaultValue);
    CHECK(num.value == 3.14);
    const langium::ast::TypeAttribute& b = *iface.attributes[1];
    CHECK(b.isOptional);
  }

  {
    auto guard_condition =
        [](const cursiv::ParseResult& r) -> const langium::ast::Condition* {
      const auto* g = r.valueAs<langium::ast::Grammar>();
      if (!g || g->rules.empty()) return nullptr;
      const auto* pr = cursiv::ast_cast<langium::ast::ParserRule>(g->rules[0]);
      const auto* group =
          pr ? cursiv::ast_cast<langium::ast::Group>(pr->definition) : nullptr;
      return group ? group->guardCondition : nullptr;
    };
    auto param_named = [](const langium::ast::Condition* c,
                          std::string_view name) {
      const auto* p = cursiv::ast_cast<langium::ast::ParameterReference>(c);
      return p != nullptr && p->parameter == name;
    };
    const std::string chainText = "entry Model: <a & b & c> 'x';";
    const auto chainResult =
        cursiv::test::expectCleanParse(*language.language.parser, chainText);
    const auto* chain = cursiv::ast_cast<langium::ast::Conjunction>(
        guard_condition(chainResult));
    REQUIRE(chain);
    REQUIRE(param_named(chain->right, "c"));
    const auto* chainLeft =
        cursiv::ast_cast<langium::ast::Conjunction>(chain->left);
    REQUIRE(chainLeft);
    REQUIRE(param_named(chainLeft->left, "a"));
    REQUIRE(param_named(chainLeft->right, "b"));
    const std::string mixText = "entry Model: <a & b | c> 'x';";
    const auto mixResult =
        cursiv::test::expectCleanParse(*language.language.parser, mixText);
    const auto* mix =
        cursiv::ast_cast<langium::ast::Disjunction>(guard_condition(mixResult));
    REQUIRE(mix);
    REQUIRE(param_named(mix->right, "c"));
    CHECK(cursiv::ast_cast<langium::ast::Conjunction>(mix->left));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  code_audit::run();
  the_examples_parse();
  return cursiv::test::report("langium_grammar_test");
}
