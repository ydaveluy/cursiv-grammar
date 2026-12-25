#include <string>
#include <string_view>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "native_followup_cases.hpp"
#include "unrealangelscript/CoreServices.hpp"
#include "unrealangelscript/ast.hpp"

namespace {

namespace ast = unrealangelscript::ast;

// Every example under example/, all of which come out clean.
const char* const kCleanExamples[] = {
    CURSIV_EXAMPLE_DIR "/Example_Actor.as", CURSIV_TEST_DIR "/declarations.as",
    CURSIV_EXAMPLE_DIR "/PickupSpawner.as", CURSIV_TEST_DIR "/statements.as",
    CURSIV_TEST_DIR "/expressions.as",      CURSIV_TEST_DIR "/preprocessor.as",
};

void the_examples_parse() {
  const auto language = cursiv::createLanguage<
      unrealangelscript::UnrealAngelscriptCoreServices,
      unrealangelscript::UnrealAngelscriptSharedCoreServices,
      unrealangelscript::install_core_module>();

  unreal_followup::run(language);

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

  // Read real field values back out of Example_Actor.as: a converter that
  // silently yields the wrong value passes every structural check above.
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_EXAMPLE_DIR "/Example_Actor.as");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& script = *result.valueAs<ast::Script>();

    REQUIRE(script.items.size() == 1);

    const auto* const decl = static_cast<const ast::VarDecl*>(script.items[0]);
    REQUIRE(decl->type == &cursiv::kAstTypeTag<ast::VarDecl>);
    REQUIRE(decl->specifiers != nullptr);
    REQUIRE(decl->specifiers->parts.size() == 1);

    const auto* const classDef =
        static_cast<const ast::ClassDef*>(decl->specifiers->parts[0]);
    REQUIRE(classDef->type == &cursiv::kAstTypeTag<ast::ClassDef>);
    CHECK(classDef->name == "AExampleActor");
    CHECK(classDef->keyword == "class");
    REQUIRE(classDef->bases.size() == 1);
    CHECK(classDef->bases[0]->name == "AActor");

    // The declared bool retains its type, name, initializer and annotation.
    bool sawExampleBool = false;
    bool sawUFunctionCallable = false;
    for (const ast::Item* const member : classDef->members) {
      if (member->type != &cursiv::kAstTypeTag<ast::PropertyDef>) continue;
      const auto& prop = *static_cast<const ast::PropertyDef*>(member);
      for (const auto* field : prop.declarators) {
        if (field->name != "ExampleUPropertyBool") continue;
        sawExampleBool = true;
        const auto* init = cursiv::ast_cast<ast::ExprInit>(field->init);
        const auto* seq =
            init ? cursiv::ast_cast<ast::LiteralSeq>(init->value) : nullptr;
        const auto* val = seq && seq->items.size() == 1
                              ? cursiv::ast_cast<ast::BoolLit>(seq->items[0])
                              : nullptr;
        REQUIRE(prop.uproperty);
        REQUIRE(prop.specifiers);
        REQUIRE(prop.specifiers->parts.size() == 1);
        REQUIRE(val);
        CHECK(!val->value);
      }
    }
    REQUIRE(sawExampleBool);

    for (const ast::Item* const member : classDef->members) {
      if (member->type != &cursiv::kAstTypeTag<ast::FunctionDef>) continue;
      const auto& fn = *static_cast<const ast::FunctionDef*>(member);
      if (fn.declarator != nullptr &&
          fn.declarator->name == "ExampleUFunction") {
        sawUFunctionCallable = true;
        REQUIRE(fn.ufunction != nullptr);
      }
    }
    CHECK(sawUFunctionCallable);
  }

  // Binary precedence: bitwise `&`/`^`/`|` bind tighter than relational and
  // equality here, matching AngelScript's own table; `^^` (logical xor)
  // sits at equality's own step, not fused with bitwise `^`.
  {
    const struct {
      const char* text;
      const char* top;
      const char* left;
    } kPrecedence[] = {
        {"a & b == c", "==", "&"},
        {"a ^ b == c", "==", "^"},
        {"a | b < c", "<", "|"},
        {"a ^^ b == c", "==", "^^"},
    };
    for (const auto& probe : kPrecedence) {
      const std::string src =
          std::string("void f(){return ") + probe.text + ";}";
      const cursiv::ParseResult result =
          cursiv::test::expectCleanParse(*language.language.parser, src);

      const auto& script = *result.valueAs<ast::Script>();
      const auto* const fn =
          static_cast<const ast::FunctionDef*>(script.items[0]);
      const auto* const ret =
          static_cast<const ast::ReturnStmt*>(fn->body->items[0]);
      REQUIRE(ret->type == &cursiv::kAstTypeTag<ast::ReturnStmt>);
      const ast::Expr* const top = ret->value;
      REQUIRE(top != nullptr);
      REQUIRE(top->type == &cursiv::kAstTypeTag<ast::BinaryExpr>);
      const auto& topBin = *static_cast<const ast::BinaryExpr*>(top);
      CHECK(topBin.op == probe.top);
      REQUIRE(topBin.left->type == &cursiv::kAstTypeTag<ast::BinaryExpr>);
      CHECK(static_cast<const ast::BinaryExpr*>(topBin.left)->op == probe.left);
    }
  }

  // `enum Name;` is the forward declaration (as_parser.cpp,
  // `ParseEnumeration`), where `class X;` stays a declaration of a tag.
  {
    const std::string src = "enum EFwd;\nenum EBased : int32;\nclass X;\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, src);

    const auto& script = *result.valueAs<ast::Script>();
    REQUIRE(script.items.size() == 3);
    REQUIRE(script.items[0]->type ==
            &cursiv::kAstTypeTag<ast::EnumForwardDecl>);
    REQUIRE(script.items[1]->type ==
            &cursiv::kAstTypeTag<ast::EnumForwardDecl>);
    CHECK(script.items[2]->type == &cursiv::kAstTypeTag<ast::VarDecl>);
  }

  // Class members: `default` reads an expression, a type and a name begin
  // properties or a function, and a constructor has no type.
  {
    const std::string src = R"(class AThing {
  default Speed = 5;
  default Mesh.Hide(true);
  private FVector Origin(1, 2), Size = 3, Next;
  int Count() const;
  AThing(int);
  private ~AThing() {};
  TArray<int> List() final {}
};
class X;)";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, src);

    const auto& script = *result.valueAs<ast::Script>();
    REQUIRE(script.items.size() == 2);
    const auto& thing = *static_cast<const ast::ClassDef*>(
        static_cast<const ast::VarDecl*>(script.items[0])
            ->specifiers->parts[0]);
    REQUIRE(thing.members.size() == 8);

    const auto* const speed =
        cursiv::ast_cast<ast::PropertyDef>(thing.members[0]);
    REQUIRE(speed != nullptr && speed->isDefault && !speed->specifiers);
    const auto* const set = cursiv::ast_cast<ast::AssignExpr>(speed->expr);
    REQUIRE(set != nullptr);
    CHECK(cursiv::ast_cast<ast::IdExpr>(set->target)->name == "Speed");
    const auto* const hide =
        cursiv::ast_cast<ast::PropertyDef>(thing.members[1]);
    REQUIRE(hide != nullptr && hide->isDefault);
    CHECK(cursiv::ast_cast<ast::CallExpr>(hide->expr) != nullptr);

    const auto* const vectors =
        cursiv::ast_cast<ast::PropertyDef>(thing.members[2]);
    REQUIRE(vectors != nullptr && vectors->declarators.size() == 3);
    CHECK(vectors->access == "private" && vectors->specifiers);
    CHECK(vectors->declarators[0]->name == "Origin");
    CHECK(vectors->declarators[0]->callArgs.size() == 2);
    CHECK(vectors->declarators[1]->init &&
          vectors->declarators[1]->callArgs.empty());
    CHECK(vectors->declarators[2]->name == "Next");
    const auto* const count =
        cursiv::ast_cast<ast::PropertyDef>(thing.members[3]);
    REQUIRE(count != nullptr && count->declarators.size() == 1);
    CHECK(count->declarators[0]->declarator->name == "Count");

    const auto* const constructor =
        cursiv::ast_cast<ast::FunctionDef>(thing.members[4]);
    REQUIRE(constructor != nullptr && !constructor->specifiers);
    CHECK(constructor->declarator->name == "AThing" && !constructor->body);
    CHECK(constructor->declarator->params->params.size() == 1);
    const auto* const destructor =
        cursiv::ast_cast<ast::FunctionDef>(thing.members[5]);
    REQUIRE(destructor != nullptr && !destructor->specifiers);
    CHECK(destructor->access == "private" && destructor->body);
    CHECK(destructor->declarator->name == "~AThing");
    CHECK(cursiv::ast_cast<ast::EmptyDecl>(thing.members[6]) != nullptr);
    const auto* const list =
        cursiv::ast_cast<ast::FunctionDef>(thing.members[7]);
    REQUIRE(list != nullptr && list->specifiers && list->body);
    CHECK(list->declarator->name == "List" && list->postSpecifiers.size() == 1);
  }

  // A specifier value in parentheses is a list of specifiers.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "UCLASS(Meta = (ScriptMixin = \"FVector\")) class A { "
        "UPROPERTY(meta = (ClampMin = \"0\", MakeEditWidget), Category = "
        "\"C\") "
        "float F; }");
    const auto* const script = result.valueAs<ast::Script>();
    REQUIRE(script != nullptr && script->items.size() == 1);
    const auto* const declared =
        cursiv::ast_cast<ast::VarDecl>(script->items[0]);
    REQUIRE(declared != nullptr && declared->specifiers != nullptr);
    const auto* const cls =
        cursiv::ast_cast<ast::ClassDef>(declared->specifiers->parts[0]);
    REQUIRE(cls != nullptr && cls->utype != nullptr);
    REQUIRE(cls->utype->annotations.size() == 1);
    CHECK(cls->utype->annotations[0]->items.size() == 1);
    const auto* const property =
        cursiv::ast_cast<ast::PropertyDef>(cls->members[0]);
    REQUIRE(property != nullptr && property->uproperty != nullptr);
    const auto& annotations = property->uproperty->annotations;
    REQUIRE(annotations.size() == 2);
    CHECK(annotations[0]->value == nullptr);
    REQUIRE(annotations[0]->items.size() == 2);
    CHECK(annotations[0]->items[0]->name == "ClampMin");
    CHECK(annotations[0]->items[0]->value != nullptr);
    CHECK(annotations[0]->items[1]->name == "MakeEditWidget");
    CHECK(annotations[1]->value != nullptr && annotations[1]->items.empty());
  }

  // A specifier's name may be quoted, and a value in parentheses that is no
  // list of specifiers is an expression.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "UFUNCTION(BlueprintCallable, Meta = (\"DisplayName\" = \"X\", "
        "\"Keywords\"), Meta = (EditCondition = (bA && bB)), "
        "Meta = (Foo.Bar = 1), Category = (\"A\") + \"B\") void f() {}");
    const auto* const script = result.valueAs<ast::Script>();
    REQUIRE(script != nullptr && script->items.size() == 1);
    const auto* const function =
        cursiv::ast_cast<ast::FunctionDef>(script->items[0]);
    REQUIRE(function != nullptr && function->ufunction != nullptr);
    const auto& annotations = function->ufunction->annotations;
    REQUIRE(annotations.size() == 5);
    const auto& quoted = annotations[1]->items;
    REQUIRE(annotations[1]->value == nullptr && quoted.size() == 2);
    CHECK(quoted[0]->name == "DisplayName" && quoted[0]->value != nullptr);
    CHECK(quoted[1]->name == "Keywords" && quoted[1]->value == nullptr);
    REQUIRE(annotations[2]->items.size() == 1);
    const auto* const condition = annotations[2]->items[0];
    CHECK(condition->name == "EditCondition" && condition->items.empty());
    CHECK(cursiv::ast_cast<ast::ParenExpr>(condition->value) != nullptr);
    CHECK(annotations[3]->items.empty());
    CHECK(cursiv::ast_cast<ast::ParenExpr>(annotations[3]->value) != nullptr);
    CHECK(annotations[4]->items.empty());
    CHECK(cursiv::ast_cast<ast::BinaryExpr>(annotations[4]->value) != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("unrealangelscript_grammar_test");
}
