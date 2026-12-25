// The grammar's smoke test: the upstream sample and this port's own
// features document both parse clean, and a few real field values read
// back -- a converter that silently gave the wrong value would still pass
// a structural-only check.

#include <memory>
#include <string>
#include <vector>

#include "alef/CoreServices.hpp"
#include "alef/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace ast = alef::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<alef::AlefCoreServices,
                                               alef::AlefSharedCoreServices,
                                               alef::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;

  {
    const auto result = cursiv::test::expectCleanParse(parser, R"ALEF(void f() {
x = 0xFF;
x = .5;
x = 1e-2;
x = "a\"b";
while(1) { continue 2; break 3; }
})ALEF");

    bool hex = false, fraction = false, exponent = false, string = false;
    bool next = false, stop = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = as<ast::NumberLit>(node)) {
        hex |= value->text == "0xFF";
        fraction |= value->text == ".5";
        exponent |= value->text == "1e-2";
      }
      if (const auto* value = as<ast::StringLit>(node))
        string |= value->text == R"ALEF("a\"b")ALEF";
      if (const auto* value = as<ast::ContinueStmt>(node))
        next |= value->level == "2";
      if (const auto* value = as<ast::BreakStmt>(node))
        stop |= value->level == "3";
    }
    REQUIRE(hex);
    REQUIRE(fraction);
    REQUIRE(exponent);
    REQUIRE(string);
    REQUIRE(next);
    CHECK(stop);
  }

  // A member prototype whose only parameter is the unnamed `*Adt`.
  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "adt Mouse { int fd; void close(*Mouse); };");
    bool receiver = false;
    for (const auto* node : result.nodes())
      if (const auto* arg = as<ast::Arg>(node)) receiver |= arg->isRestStar;
    CHECK(receiver);
  }

  // Preprocessor lines are skipped, continued lines included.
  {
    const auto result = cursiv::test::expectCleanParse(
        parser,
        "#include\t<alef.h>\n#define MAX(a, b) \\\r\n\t((a) > (b))\nint n;\n");
    const auto* program = as<ast::Program>(result.value);
    REQUIRE(program != nullptr);
    REQUIRE(program->decls.size() == 1);
    const auto* var = as<ast::VarDecl>(program->decls[0]);
    CHECK(var && var->vars.size() == 1 &&
          var->vars[0]->declarator->name == "n");
  }

  // example1.alef: the upstream corpus's own sample.
  {
    const std::string text = cursiv::test::readFile(CURSIV_EXAMPLE_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* program = as<ast::Program>(result.value);
    REQUIRE(program != nullptr);
    REQUIRE(program->decls.size() == 2);

    const auto* func = as<ast::FuncDecl>(program->decls[0]);
    REQUIRE(func != nullptr);
    REQUIRE(func->declarator != nullptr);
    CHECK(func->declarator->name == "func");
    REQUIRE(func->returnType != nullptr);
    REQUIRE(func->returnType->tupleTypes.size() == 3);
    const auto* byteStar = func->returnType->tupleTypes[1];
    REQUIRE(byteStar != nullptr);
    REQUIRE(byteStar->pointers.size() == 1);
    REQUIRE(func->body != nullptr);
    REQUIRE(func->body->stmts.size() == 1);
    const auto* ret = as<ast::ReturnStmt>(func->body->stmts[0]);
    const auto* tuple =
        ret != nullptr ? as<ast::TupleExpr>(ret->value) : nullptr;
    REQUIRE(tuple != nullptr);
    REQUIRE(tuple->items.size() == 3);

    const auto* main = as<ast::FuncDecl>(program->decls[1]);
    REQUIRE(main != nullptr);
    REQUIRE(main->body != nullptr);
    CHECK(main->body->autos.size() == 3);
  }

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/channels.alef";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(parser, text, path);
  }

  // features.alef: this port's own document, one of each remaining
  // construct.
  {
    const std::string text = cursiv::test::readFile(CURSIV_TEST_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* program = as<ast::Program>(result.value);
    REQUIRE(program != nullptr);

    const auto* adt =
        as<ast::AdtType>(as<ast::TypeDecl>(program->decls[0])->type);
    REQUIRE(adt != nullptr);
    REQUIRE(adt->members.size() == 1);

    const auto* aggr =
        as<ast::AggrType>(as<ast::TypeDecl>(program->decls[1])->type);
    REQUIRE(aggr != nullptr);
    REQUIRE(aggr->tags.size() == 2);
    CHECK(aggr->tags[0] == "Rect");
    CHECK(aggr->tags[1] == "RectTag");

    const auto* enumType =
        as<ast::EnumType>(as<ast::TypeDecl>(program->decls[3])->type);
    REQUIRE(enumType != nullptr);
    REQUIRE(enumType->members.size() == 3);
    CHECK(enumType->members[0]->name == "red");
    REQUIRE(enumType->members[0]->value != nullptr);

    bool foundMethod = false, foundBinAssign = false, foundLabel = false,
         foundGoto = false, foundAlloc = false, foundDollar = false;
    for (const ast::Decl* decl : program->decls) {
      const auto* func = as<ast::FuncDecl>(decl);
      if (func == nullptr) continue;
      if (func->receiver != nullptr && func->receiver->name == "Point" &&
          func->methodName == "origin")
        foundMethod = true;
      if (func->declarator != nullptr && func->declarator->name == "main" &&
          func->body != nullptr) {
        for (const ast::Stmt* stmt : func->body->stmts) {
          if (const auto* label = as<ast::LabeledStmt>(stmt);
              label != nullptr && label->name == "loop") {
            foundLabel = true;
            const auto* ifStmt = as<ast::IfStmt>(label->body);
            const auto* gotoStmt = ifStmt != nullptr
                                       ? as<ast::GotoStmt>(ifStmt->thenBranch)
                                       : nullptr;
            // `.get()` needs the full document/linker pipeline (parse alone
            // does not resolve it); the cli's own run over this file
            // confirms end-to-end resolution -- here just the parsed shape.
            if (gotoStmt != nullptr && gotoStmt->target.refText == "loop")
              foundGoto = true;
          }
          if (as<ast::AllocStmt>(stmt) != nullptr) foundAlloc = true;
          const auto* exprStmt = as<ast::ExprStmt>(stmt);
          const auto* bin = exprStmt != nullptr
                                ? as<ast::BinaryExpr>(exprStmt->value)
                                : nullptr;
          if (bin != nullptr && bin->op == "<-=") foundBinAssign = true;
          const auto* strAssign = exprStmt != nullptr
                                      ? as<ast::BinaryExpr>(exprStmt->value)
                                      : nullptr;
          if (strAssign != nullptr) {
            const auto* dollar = as<ast::StringLit>(strAssign->right);
            if (dollar != nullptr && dollar->dollar) foundDollar = true;
          }
        }
      }
    }
    REQUIRE(foundMethod);
    REQUIRE(foundBinAssign);
    REQUIRE(foundLabel);
    REQUIRE(foundGoto);
    REQUIRE(foundAlloc);
    CHECK(foundDollar);
  }

  // Precedence, checked at AST level: `*`/`/`/`%`
  // tighter than `+`/`-`, tighter than `<<`/`>>`, tighter than the
  // bounded-iteration `::`, tighter than the relational operators.
  {
    const auto value_of = [&](const std::string& expr) -> const ast::Expr* {
      static std::vector<std::unique_ptr<std::string>> kept;
      kept.push_back(
          std::make_unique<std::string>("void f(){ x = " + expr + "; }"));
      static std::vector<cursiv::ParseResult> results;
      results.push_back(
          cursiv::test::expectCleanParse(parser, *kept.back(), expr));
      const auto* program = as<ast::Program>(results.back().value);
      const auto* func = program != nullptr && !program->decls.empty()
                             ? as<ast::FuncDecl>(program->decls[0])
                             : nullptr;
      const auto* exprStmt = func != nullptr && func->body != nullptr &&
                                     func->body->stmts.size() == 1
                                 ? as<ast::ExprStmt>(func->body->stmts[0])
                                 : nullptr;
      const auto* assign =
          exprStmt != nullptr ? as<ast::BinaryExpr>(exprStmt->value) : nullptr;
      return assign != nullptr ? assign->right : nullptr;
    };
    const auto binary = [](const ast::Expr* e,
                           const char* op) -> const ast::BinaryExpr* {
      const auto* b = as<ast::BinaryExpr>(e);
      return b != nullptr && b->op == op ? b : nullptr;
    };

    // `a + b << c` is `(a + b) << c`: `+` binds tighter than `<<`.
    {
      const auto* shift = binary(value_of("a + b << c"), "<<");
      REQUIRE(shift != nullptr);
      CHECK(binary(shift->left, "+") != nullptr);
    }
    // `a << b :: c` is `(a << b) :: c`: `<<` binds tighter than `::`.
    {
      const auto* iter = binary(value_of("a << b :: c"), "::");
      REQUIRE(iter != nullptr);
      CHECK(binary(iter->left, "<<") != nullptr);
    }
    // `a :: b < c` is `(a :: b) < c`: `::` binds tighter than `<`.
    {
      const auto* rel = binary(value_of("a :: b < c"), "<");
      REQUIRE(rel != nullptr);
      CHECK(binary(rel->left, "::") != nullptr);
    }
    // The manual's own example: `to[0::strlen(from)+1]` reads the bound as
    // `0 :: (strlen(from) + 1)`, not `(0 :: strlen(from)) + 1`.
    {
      const auto* iter = binary(value_of("0 :: g(x)+1"), "::");
      REQUIRE(iter != nullptr);
      CHECK(binary(iter->right, "+") != nullptr);
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("alef_grammar_test");
}
