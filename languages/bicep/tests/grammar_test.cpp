// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a Program at the root; a few
// field values are read back to catch a silently-wrong converter, and one
// authored document (tests/extras.bicep, never counted as example corpus)
// exercises constructs no upstream file reaches. Targeted helpers also check
// native syntax boundaries and complete AST ownership.

#include <filesystem>
#include <string>

#include "bicep/CoreServices.hpp"
#include "bicep/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "declarations_types.hpp"
#include "postfix_cases.hpp"

namespace {

namespace fs = std::filesystem;
namespace ast = bicep::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  return (node != nullptr && node->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(node)
             : nullptr;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<bicep::BicepCoreServices,
                                               bicep::BicepSharedCoreServices,
                                               bicep::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;
  bicep_postfix::run(language.language);
  bicep_declarations_types::run(language.language);

  // Microsoft Parser.Program accepts either a newline or EOF after a
  // declaration; Lexer.ScanString accepts a dollar not followed by `{`.
  for (const char* source :
       {"param p string", "var x = 1", "type T = string",
        "metadata description = 'price $5'", "output x string = '$'",
        "resource r 'Provider/type@2023-01-01' = {}",
        "module m './other.bicep' = {}", "import 'sys@1.0.0' as sys",
        "var x = 1 // trailing comment",
        "var x = 1\n#disable-next-line no-unused-vars"}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* program = as<ast::Program>(result.value);

    REQUIRE(program != nullptr);
    CHECK(program->body.size() == 1);
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, "var x = 'price $5 ${name} $'");
    const auto* program = as<ast::Program>(result.value);
    const auto* decl = program != nullptr && program->body.size() == 1
                           ? as<ast::VariableDecl>(program->body[0])
                           : nullptr;
    const auto* string =
        decl != nullptr ? as<ast::InterpString>(decl->value) : nullptr;

    REQUIRE(string != nullptr);
    REQUIRE(string->quasis.size() == 2);
    REQUIRE(string->expressions.size() == 1);
    CHECK(string->quasis[0] == "price $5 ");
    CHECK(string->quasis[1] == " $");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        parser,
        "@description('sum')\n"
        "func add(\n a int,\n b int,\n) int =>\n a + b\n"
        "assert sumIsThree = add(1, 2) == 3");
    const auto* program = as<ast::Program>(result.value);
    const auto* function = program != nullptr && program->body.size() == 2
                               ? as<ast::FunctionDecl>(program->body[0])
                               : nullptr;
    const auto* assertion = program != nullptr && program->body.size() == 2
                                ? as<ast::AssertDecl>(program->body[1])
                                : nullptr;
    const auto* returnType = function != nullptr
                                 ? as<ast::AmbientType>(function->returnType)
                                 : nullptr;
    const auto* body =
        function != nullptr ? as<ast::BinaryExpr>(function->body) : nullptr;
    const auto* value =
        assertion != nullptr ? as<ast::BinaryExpr>(assertion->value) : nullptr;

    REQUIRE(function != nullptr);
    CHECK(function->name == "add");
    REQUIRE(function->decorators.size() == 1);
    REQUIRE(function->parameters.size() == 2);
    CHECK(function->parameters[0]->name == "a");
    CHECK(function->parameters[1]->name == "b");
    REQUIRE(returnType != nullptr);
    CHECK(returnType->name == "int");
    REQUIRE(body != nullptr);
    CHECK(body->op == "+");
    REQUIRE(assertion != nullptr);
    CHECK(assertion->name == "sumIsThree");
    REQUIRE(value != nullptr);
    CHECK(value->op == "==");
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, "func zero() int => 0");
    const auto* program = as<ast::Program>(result.value);
    const auto* function = program != nullptr && program->body.size() == 1
                               ? as<ast::FunctionDecl>(program->body[0])
                               : nullptr;

    REQUIRE(function != nullptr);
    CHECK(function->parameters.empty());
  }

  int count = 0;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR "/example")) {
    if (!entry.is_regular_file() || entry.path().extension() != ".bicep")
      continue;
    ++count;

    const std::string text = cursiv::test::readFile(entry.path().string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        parser, text, entry.path().filename().string());

    const auto* const root = result.valueAs<ast::Program>();
    CHECK(root != nullptr);
  }
  REQUIRE(count != 0);

  // -- Field readback: a converter that silently yields the wrong value
  // passes every structural check above. ----

  {
    const std::string text = cursiv::test::readFile(
        (fs::path(CURSIV_EXAMPLE_DIR) / "example" / "targetScope.bicep")
            .string());
    const cursiv::ParseResult result = parser.parse(text, cursiv::kNoCancel);
    const auto* program = as<ast::Program>(result.value);
    CHECK(program != nullptr && program->body.size() == 1);
    if (program != nullptr && program->body.size() == 1) {
      const auto* decl = as<ast::TargetScopeDecl>(program->body[0]);
      const auto* value =
          decl != nullptr ? as<ast::InterpString>(decl->value) : nullptr;
      CHECK(value != nullptr && value->quasis.size() == 1 &&
            value->quasis[0] == "test");
    }
  }

  {
    const std::string text = cursiv::test::readFile(
        (fs::path(CURSIV_EXAMPLE_DIR) / "example" / "program.bicep").string());
    const cursiv::ParseResult result = parser.parse(text, cursiv::kNoCancel);
    const auto* program = as<ast::Program>(result.value);
    const auto* first = program != nullptr && !program->body.empty()
                            ? as<ast::ParameterDecl>(program->body[0])
                            : nullptr;
    CHECK(first != nullptr && first->name == "name");
  }

  {
    const std::string text = cursiv::test::readFile(
        (fs::path(CURSIV_EXAMPLE_DIR) / "example" / "typeDecl.bicep").string());
    const cursiv::ParseResult result = parser.parse(text, cursiv::kNoCancel);
    const auto* program = as<ast::Program>(result.value);
    const auto* first = program != nullptr && !program->body.empty()
                            ? as<ast::TypeDecl>(program->body[0])
                            : nullptr;
    const auto* literal =
        first != nullptr ? as<ast::LiteralType>(first->type) : nullptr;
    const auto* number =
        literal != nullptr ? as<ast::NumberLit>(literal->value) : nullptr;
    CHECK(number != nullptr && number->text == "98765432123456789");
  }

  // -- The authored document, exercising constructs no example/ file
  // reaches: bool/union/object/tuple/paren/named types, a lambda, string
  // escapes, a multiline string, nested-resource access. ----
  {
    const std::string text = cursiv::test::readFile(
        (fs::path(CURSIV_TEST_DIR) / "extras.bicep").string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* program = as<ast::Program>(result.value);
    CHECK(program != nullptr && program->body.size() == 13);

    // `a + b * c == d && e || f ?? g`: multiplicative > additive >
    // equality > && > || > ?? (Microsoft Learn, "Bicep operators",
    // Operator precedence and associativity).
    const auto* prec = program != nullptr && program->body.size() == 13
                           ? as<ast::VariableDecl>(program->body[12])
                           : nullptr;
    const auto* coalesce =
        prec != nullptr ? as<ast::BinaryExpr>(prec->value) : nullptr;
    const auto* orExpr =
        coalesce != nullptr ? as<ast::BinaryExpr>(coalesce->left) : nullptr;
    const auto* andExpr =
        orExpr != nullptr ? as<ast::BinaryExpr>(orExpr->left) : nullptr;
    const auto* eqExpr =
        andExpr != nullptr ? as<ast::BinaryExpr>(andExpr->left) : nullptr;
    const auto* addExpr =
        eqExpr != nullptr ? as<ast::BinaryExpr>(eqExpr->left) : nullptr;
    const auto* mulExpr =
        addExpr != nullptr ? as<ast::BinaryExpr>(addExpr->right) : nullptr;
    CHECK(coalesce != nullptr && coalesce->op == "??" && orExpr != nullptr &&
          orExpr->op == "||" && andExpr != nullptr && andExpr->op == "&&" &&
          eqExpr != nullptr && eqExpr->op == "==" && addExpr != nullptr &&
          addExpr->op == "+" && mulExpr != nullptr && mulExpr->op == "*");
  }

  // The native parser accepts both newline-separated and inline objects.
  {
    const std::string source = "var x = {\n  a: 1\n}\nvar y = { a: 1 }\n";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* program = as<ast::Program>(result.value);
    REQUIRE(program);
    REQUIRE(program->body.size() == 2);
    for (const auto* statement : program->body) {
      const auto* variable = as<ast::VariableDecl>(statement);
      REQUIRE(variable);
      const auto* object = as<ast::ObjectExpr>(variable->value);
      REQUIRE(object);
      REQUIRE(object->properties.size() == 1);
      const auto* property = object->properties[0];
      REQUIRE(property);
      const auto* number = as<ast::NumberLit>(property->value);
      REQUIRE(number);
      CHECK(property->name == "a");
      CHECK(number->text == "1");
      CHECK(object->parent == variable);
      CHECK(property->parent == object);
      CHECK(number->parent == property);
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bicep_grammar_test");
}
