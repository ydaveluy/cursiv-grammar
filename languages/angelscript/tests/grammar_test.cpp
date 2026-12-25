#include <string>

#include "angelscript/CoreServices.hpp"
#include "angelscript/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace ast = angelscript::ast;

// The examples cover little; the three documents beside this test
// carry everything else the grammar can say.
const char* const kCleanExamples[] = {
    CURSIV_EXAMPLE_DIR "/EditorGizmo.as",
    CURSIV_EXAMPLE_DIR "/EditorTerrain.as",
    CURSIV_EXAMPLE_DIR "/example1.as",
    CURSIV_TEST_DIR "/declarations.as",
    CURSIV_TEST_DIR "/statements.as",
    CURSIV_TEST_DIR "/expressions.as",
};

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<angelscript::AngelscriptCoreServices,
                             angelscript::AngelscriptSharedCoreServices,
                             angelscript::install_core_module>();

  // AngelCode's BNF: attributes are zero-or-more; index arguments use
  // the same optional name prefix at every position; empty scripts are legal.
  for (const char* text : {"", "namespace Empty {}", "namespace A::B {}",
                           "import void plain() from 'mod';",
                           "class C { int value { get; set {} } }",
                           "void f() { a[0, 1, named: 2]; }",
                           "uint a=0xAF; uint b=0B101; uint c=0o77;"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
  }
  // The script builder's directives: `#include` is an item, the others are
  // skipped.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "#!run\n#include \"a.as\"\n#pragma once\n"
        "#if SERVER\nint n;\n#endif\n#include 'b.as'\n");
    const auto* script = result.valueAs<ast::Script>();
    REQUIRE(script != nullptr);
    REQUIRE(script->items.size() == 3);
    const auto* first = cursiv::ast_cast<ast::IncludeDecl>(script->items[0]);
    const auto* last = cursiv::ast_cast<ast::IncludeDecl>(script->items[2]);
    CHECK(first && first->path == "\"a.as\"");
    CHECK(last && last->path == "'b.as'");
    CHECK(cursiv::ast_cast<ast::VarDecl>(script->items[1]));
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class C { void f() override final; int p { get final property; } } "
        "import void f() explicit property from 'mod';");
    unsigned sequences = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* f = cursiv::ast_cast<ast::FuncDecl>(node)) {
        REQUIRE(f->attr.size() == 2);
        CHECK(f->attr[0] == "override");
        CHECK(f->attr[1] == "final");
        ++sequences;
      }
      if (const auto* a = cursiv::ast_cast<ast::AccessorDecl>(node)) {
        REQUIRE(a->attr.size() == 2);
        CHECK(a->attr[0] == "final");
        CHECK(a->attr[1] == "property");
        ++sequences;
      }
      if (const auto* i = cursiv::ast_cast<ast::ImportDecl>(node)) {
        REQUIRE(i->attr.size() == 2);
        CHECK(i->attr[0] == "explicit");
        CHECK(i->attr[1] == "property");
        ++sequences;
      }
    }
    CHECK(sequences == 3);
  }
  // `name(...)` is a call even where the name is a type's: only a primitive,
  // generic or array type is constructed.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "void f() { g(1, 2); ::A::Vec(3); array<int>::h(); g(4)(5); x.y(6); "
        "x.y = z == 7; int(8); array<int>(9); Vec[](10); Vec v(11); "
        "w = array<int> = {12}; }");
    std::string calls, types;
    unsigned members = 0, values = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* call = cursiv::ast_cast<ast::CallExpr>(node)) {
        calls += call->rooted ? "::" : "";
        for (const auto* segment : call->scope)
          calls += std::string(segment->name) + "::";
        calls += std::string(call->name) +
                 std::to_string(call->args->items.size()) + " ";
      }
      if (const auto* made = cursiv::ast_cast<ast::ConstructExpr>(node))
        types += std::string(made->type->name) + " ";
      if (const auto* list = cursiv::ast_cast<ast::InitListExpr>(node))
        types += "=" + std::string(list->type ? list->type->name : "") + " ";
      members += cursiv::ast_cast<ast::MemberExpr>(node) != nullptr;
      values += cursiv::ast_cast<ast::VarAccessExpr>(node) != nullptr;
    }
    CHECK(calls == "g2 ::A::Vec1 array::h0 g1 ");
    CHECK(types == "int array Vec =array ");
    CHECK(members == 1);
    CHECK(values == 4);
  }
  for (const char* text :
       {"uint a=0xG;", "uint a=0b2;", "uint a=0o8;", "uint a=0dA;",
        "void f() { const g(1); }", "void f() { const A::g(); }"}) {
    const auto result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  // Native strings share their lexical form in expressions and imports.
  // Keep the raw spelling, including escapes and heredoc contents, in the AST.
  for (const char* literal :
       {R"("a\"b\\c")", R"('a\'b')", R"("\0\n\r\t\xA\x00FF\u00E9\U0001F600")",
        "\"\"\"\nfirst \"quoted\" line\nsecond\n\"\"\"",
        "\"first\" /* join */ 'second'"}) {
    const std::string text = std::string("string value = ") + literal + ";";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);

    unsigned count = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<ast::LiteralExpr>(node)) {
        ++count;
        REQUIRE(std::string_view(literal).find("/*") !=
                    std::string_view::npos ||
                value->text == literal);
        REQUIRE(std::string_view(literal).find("/*") ==
                    std::string_view::npos ||
                value->text == "\"first\"'second'");
      }
    }
    CHECK(count == 1);
  }
  for (const char* literal : {R"("\q")", R"("\u123")", "\"line\nline\""}) {
    const std::string text = std::string("string value = ") + literal + ";";
    const auto result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "int value = 8 >> 1 >> 1 < 5;");
    const ast::BinExpr* comparison = nullptr;
    for (const auto* node : result.nodes()) {
      if (const auto* binary = cursiv::ast_cast<ast::BinExpr>(node);
          binary && binary->op == "<")
        comparison = binary;
    }
    const auto* shift =
        comparison ? cursiv::ast_cast<ast::BinExpr>(comparison->left) : nullptr;
    const auto* left =
        shift ? cursiv::ast_cast<ast::BinExpr>(shift->left) : nullptr;

    REQUIRE(shift);
    CHECK(shift->op == ">>");
    REQUIRE(left);
    CHECK(left->op == ">>");
  }
  for (const char* op : {">>", ">>>", "<<"}) {
    const std::string text = std::string("int value = 8 ") + op + " 1;";
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
  }
  for (const char* op : {"> >", ">/* gap */>", ">> >", "< <"}) {
    const std::string text = std::string("int value = 8 ") + op + " 1;";
    const auto result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  for (const char* const path : kCleanExamples) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<ast::Script>();
    REQUIRE(root != nullptr);
    const auto& script = *root;
    CHECK(!script.items.empty());
  }

  // Read real field values back out of declarations.as: a converter that
  // silently yields the wrong value passes every structural check above.
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/declarations.as");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& script = *result.valueAs<ast::Script>();

    const ast::ImportDecl* import = nullptr;
    const ast::NamespaceDecl* game = nullptr;
    for (const ast::Item* const item : script.items) {
      if (item->type == &cursiv::kAstTypeTag<ast::ImportDecl>)
        import = static_cast<const ast::ImportDecl*>(item);
      if (item->type == &cursiv::kAstTypeTag<ast::NamespaceDecl>)
        game = static_cast<const ast::NamespaceDecl*>(item);
    }
    REQUIRE(import != nullptr);
    CHECK(import->name == "notify");
    CHECK(import->source == "\"log.as\"");
    REQUIRE(game != nullptr);
    CHECK(game->name == "Game");

    const ast::EnumDecl* status = nullptr;
    const ast::ClassDecl* entity = nullptr;
    for (const ast::Item* const item : game->items) {
      if (item->type == &cursiv::kAstTypeTag<ast::EnumDecl>) {
        const auto* const e = static_cast<const ast::EnumDecl*>(item);
        if (e->name == "Status") status = e;
      }
      if (item->type == &cursiv::kAstTypeTag<ast::ClassDecl>) {
        const auto* const c = static_cast<const ast::ClassDecl*>(item);
        if (c->name == "Entity") entity = c;
      }
    }
    REQUIRE(status != nullptr);
    REQUIRE(status->values.size() == 3);
    CHECK(status->values[1]->name == "Running");
    REQUIRE(status->values[1]->value != nullptr);

    REQUIRE(entity != nullptr);
    REQUIRE(entity->bases.size() == 2);
    CHECK(entity->bases[0] == "Base");
    CHECK(entity->bases[1] == "IUpdatable");

    bool sawDamage = false;
    bool sawHealth = false;
    for (const ast::Item* const member : entity->members) {
      if (member->type == &cursiv::kAstTypeTag<ast::FuncDecl>) {
        const auto& fn = *static_cast<const ast::FuncDecl*>(member);
        if (fn.name == "damage") {
          sawDamage = true;
          REQUIRE(fn.params != nullptr);
          REQUIRE(fn.params->params.size() == 2);
          REQUIRE(fn.params->params[1]->defaultValue != nullptr);
        }
      }
      if (member->type == &cursiv::kAstTypeTag<ast::VirtPropDecl>) {
        const auto& vp = *static_cast<const ast::VirtPropDecl*>(member);
        if (vp.name == "health") {
          sawHealth = true;
          REQUIRE(vp.accessors.size() == 2);
        }
      }
    }
    REQUIRE(sawDamage);
    CHECK(sawHealth);
  }

  // Read a few values back out of expressions.as too: the shift operator
  // built from adjacent `<`/`>` tokens, and the precedence ladder.
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/expressions.as");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& script = *result.valueAs<ast::Script>();

    bool sawShift = false;
    const ast::BinExpr* precMulAdd = nullptr;
    const ast::BinExpr* precPow = nullptr;
    const ast::BinExpr* precBitEq = nullptr;
    const ast::BinExpr* precShiftRel = nullptr;
    for (const ast::Item* const item : script.items) {
      if (item->type != &cursiv::kAstTypeTag<ast::FuncDecl>) continue;
      const auto& fn = *static_cast<const ast::FuncDecl*>(item);
      if (fn.name != "showcase" || fn.body == nullptr) continue;
      for (const ast::Item* const stmt : fn.body->items) {
        if (stmt->type != &cursiv::kAstTypeTag<ast::VarDecl>) continue;
        const auto& decl = *static_cast<const ast::VarDecl*>(stmt);
        for (const ast::VarInit* const init : decl.declarators) {
          if (init->initExpr == nullptr ||
              init->initExpr->type != &cursiv::kAstTypeTag<ast::BinExpr>)
            continue;
          const auto* const bin =
              static_cast<const ast::BinExpr*>(init->initExpr);
          if (init->name == "shiftedLeft" && bin->op == "<<") sawShift = true;
          if (init->name == "precMulAdd") precMulAdd = bin;
          if (init->name == "precPow") precPow = bin;
          if (init->name == "precBitEq") precBitEq = bin;
          if (init->name == "precShiftRel") precShiftRel = bin;
        }
      }
    }
    REQUIRE(sawShift);

    const auto isBin = [](const ast::Expr* e, const char* op) {
      return e != nullptr && e->type == &cursiv::kAstTypeTag<ast::BinExpr> &&
             static_cast<const ast::BinExpr*>(e)->op == op;
    };

    // 1 + 2 * 3 reads as 1 + (2 * 3): the right operand of + is a * BinExpr.
    REQUIRE(precMulAdd != nullptr);
    CHECK(precMulAdd->op == "+");
    REQUIRE(isBin(precMulAdd->right, "*"));

    // 2 ** 3 ** 2 is left-associative: the left operand of the outer ** is
    // itself a ** BinExpr.
    REQUIRE(precPow != nullptr);
    CHECK(precPow->op == "**");
    REQUIRE(isBin(precPow->left, "**"));

    // 1 & 3 == 3 reads as (1 & 3) == 3: AngelScript ranks & tighter than ==,
    // the reverse of C.
    REQUIRE(precBitEq != nullptr);
    CHECK(precBitEq->op == "==");
    REQUIRE(isBin(precBitEq->left, "&"));

    // 1 << 2 < 8 reads as (1 << 2) < 8, though << and < open on the same
    // token.
    REQUIRE(precShiftRel != nullptr);
    CHECK(precShiftRel->op == "<");
    CHECK(isBin(precShiftRel->left, "<<"));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("angelscript_grammar_test");
}
