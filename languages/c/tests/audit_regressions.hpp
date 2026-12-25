#pragma once
#include <string>

#include "c/ast.hpp"
#include "c/generated/C/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = c::generated::C::createParser();

  namespace ast = c::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "double x = 0x1.fp2; unsigned long n=1'000; enum E : unsigned int { A }; "
      "typedef int T; void f(void) { T * x; T(y); }");

  auto* tu = as<ast::TranslationUnit>(r.value);
  auto* d =
      tu && !tu->items.empty() ? as<ast::Declaration>(tu->items[0]) : nullptr;
  auto* init = d && !d->declarators.empty()
                   ? as<ast::ExprInit>(d->declarators[0]->init)
                   : nullptr;
  auto* f = tu && tu->items.size() == 5 ? as<ast::FunctionDef>(tu->items[4])
                                        : nullptr;
  CHECK(init && as<ast::FloatLit>(init->value) &&
        as<ast::FloatLit>(init->value)->text == "0x1.fp2");
  auto* enumDecl =
      tu && tu->items.size() > 2 ? as<ast::Declaration>(tu->items[2]) : nullptr;
  auto* enumType = enumDecl && enumDecl->specifiers &&
                           enumDecl->specifiers->types.size() == 1
                       ? as<ast::EnumType>(enumDecl->specifiers->types[0])
                       : nullptr;
  CHECK(enumType && enumType->hasUnderlyingColon && enumType->underlying &&
        enumType->enumerators.size() == 1);
  auto* shape = f && f->body && f->body->items.size() == 2
                    ? as<ast::AmbiguousStmt>(f->body->items[0])
                    : nullptr;
  CHECK(shape && shape->leftName == "T" && shape->form == "*" &&
        shape->rightName == "x");
  auto* paren = f && f->body && f->body->items.size() == 2
                    ? as<ast::AmbiguousStmt>(f->body->items[1])
                    : nullptr;
  CHECK(paren && paren->form == "(" && paren->rightName == "y");
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "enum E; extern enum E fn(void); enum E fn(void) { return A; }");
    const auto* unit = as<ast::TranslationUnit>(result.value);
    const auto* declaration = unit && unit->items.size() == 3
                                  ? as<ast::Declaration>(unit->items[1])
                                  : nullptr;
    const auto* function = unit && unit->items.size() == 3
                               ? as<ast::FunctionDef>(unit->items[2])
                               : nullptr;
    const auto* tag = declaration && declaration->specifiers &&
                              declaration->specifiers->types.size() == 1
                          ? as<ast::EnumType>(declaration->specifiers->types[0])
                          : nullptr;
    CHECK(tag && tag->name == "E" && !tag->underlying &&
          declaration->declarators.size() == 1 &&
          declaration->declarators[0]->declarator->name == "fn" && function &&
          function->declarator->name == "fn");
  }
  {
    for (const auto name :
         {"\u203F", "\u00B7", "\u20AC", "\u00B2", "\u0378", "int\u20AC",
          "int\u00B7", "\U0001F600", "int\U0001F600"}) {
      const std::string source = std::string("int ") + name +
                                 "; int legacy(void) { return " + name + "; }";
      const auto result = cursiv::test::expectCleanParse(*parser, source);
      const auto* unit = as<ast::TranslationUnit>(result.value);
      const auto* declaration = unit && unit->items.size() == 2
                                    ? as<ast::Declaration>(unit->items[0])
                                    : nullptr;
      const auto* function = unit && unit->items.size() == 2
                                 ? as<ast::FunctionDef>(unit->items[1])
                                 : nullptr;
      const auto* statement =
          function && function->body && function->body->items.size() == 1
              ? as<ast::ReturnStmt>(function->body->items[0])
              : nullptr;
      const auto* identifier =
          statement ? as<ast::Ident>(statement->value) : nullptr;
      CHECK(declaration && declaration->declarators.size() == 1 &&
            declaration->declarators[0]->declarator->name == name &&
            identifier && identifier->name == name);
    }
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(*parser, "unsigned char c = u8'a';");
    const auto* unit = as<ast::TranslationUnit>(result.value);
    const auto* declaration = unit && unit->items.size() == 1
                                  ? as<ast::Declaration>(unit->items[0])
                                  : nullptr;
    const auto* initializer =
        declaration && declaration->declarators.size() == 1
            ? as<ast::ExprInit>(declaration->declarators[0]->init)
            : nullptr;
    const auto* literal =
        initializer ? as<ast::CharLit>(initializer->value) : nullptr;
    CHECK(literal && literal->text == "u8'a'");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser, "unsigned _BitInt(9) value = 123uwb;");
    const auto* unit = as<ast::TranslationUnit>(result.value);
    const auto* declaration = unit && unit->items.size() == 1
                                  ? as<ast::Declaration>(unit->items[0])
                                  : nullptr;
    const auto* type =
        declaration && declaration->specifiers &&
                declaration->specifiers->types.size() == 1
            ? as<ast::BuiltinType>(declaration->specifiers->types[0])
            : nullptr;
    const auto* width = type ? as<ast::IntLit>(type->bitWidth) : nullptr;
    const auto* initializer =
        declaration && declaration->declarators.size() == 1
            ? as<ast::ExprInit>(declaration->declarators[0]->init)
            : nullptr;
    const auto* literal =
        initializer ? as<ast::IntLit>(initializer->value) : nullptr;
    CHECK(type && type->keywords.size() == 2 &&
          type->keywords[0] == "unsigned" && type->keywords[1] == "_BitInt" &&
          width && width->text == "9" && literal && literal->text == "123uwb");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser, "unsigned const long int value;");
    const auto* unit = as<ast::TranslationUnit>(result.value);
    const auto* declaration = unit && unit->items.size() == 1
                                  ? as<ast::Declaration>(unit->items[0])
                                  : nullptr;
    const auto* specifiers = declaration ? declaration->specifiers : nullptr;
    const auto* first = specifiers && specifiers->types.size() == 2
                            ? as<ast::BuiltinType>(specifiers->types[0])
                            : nullptr;
    const auto* last = specifiers && specifiers->types.size() == 2
                           ? as<ast::BuiltinType>(specifiers->types[1])
                           : nullptr;
    CHECK(first && last && specifiers->qualifiers.size() == 1 &&
          specifiers->qualifiers[0] == "const" && first->keywords.size() == 1 &&
          first->keywords[0] == "unsigned" && last->keywords.size() == 2 &&
          last->keywords[0] == "long" && last->keywords[1] == "int" &&
          declaration->declarators.size() == 1 &&
          declaration->declarators[0]->declarator->name == "value");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "int a<:3:>; void proto(int a<:*:>); "
        "int choose(int x) <% return __builtin_choose_expr(1+1,x+2,(int)0); "
        "%>");
    const auto* unit = as<ast::TranslationUnit>(result.value);
    const auto* prototype = unit && unit->items.size() == 3
                                ? as<ast::Declaration>(unit->items[1])
                                : nullptr;
    const auto* function = unit && unit->items.size() == 3
                               ? as<ast::FunctionDef>(unit->items[2])
                               : nullptr;
    const auto* suffix =
        prototype && prototype->declarators.size() == 1 &&
                prototype->declarators[0]->declarator->suffixes.size() == 1
            ? as<ast::FunctionSuffix>(
                  prototype->declarators[0]->declarator->suffixes[0])
            : nullptr;
    const auto* array =
        suffix && suffix->params.size() == 1 && suffix->params[0]->declarator &&
                suffix->params[0]->declarator->suffixes.size() == 1
            ? as<ast::ArraySuffix>(suffix->params[0]->declarator->suffixes[0])
            : nullptr;
    const auto* statement =
        function && function->body && function->body->items.size() == 1
            ? as<ast::ReturnStmt>(function->body->items[0])
            : nullptr;
    const auto* builtin =
        statement ? as<ast::BuiltinExpr>(statement->value) : nullptr;
    CHECK(array && array->isStar && !array->size && builtin &&
          builtin->args.size() == 3 && as<ast::BinaryExpr>(builtin->args[0]) &&
          as<ast::BinaryExpr>(builtin->args[1]) &&
          as<ast::CastExpr>(builtin->args[2]));
  }
  // Specifiers, K&R declarations and attributes with their owner, and what
  // follows a label: its statement, or a declaration it does not own.
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "static T *f(a) T a; { case 0: case 1: g(a); case 2: T (*p); "
        "l: T *q = a; m: _BitInt(9) n; default: return (a); }\n"
        "h(void) {}\n"
        "int (*p)(void) __attribute__((x)), q __attribute__((y));\n"
        "unsigned long _BitInt(9) n;");
    const auto* unit = as<ast::TranslationUnit>(result.value);
    REQUIRE(unit && unit->items.size() == 4);
    const auto* f = as<ast::FunctionDef>(unit->items[0]);
    REQUIRE(f && f->specifiers && f->body && f->body->items.size() == 7);
    CHECK(f->specifiers->qualifiers.size() == 1 &&
          f->specifiers->types.size() == 1 && f->declarator->name == "f" &&
          f->declarator->pointers.size() == 1 &&
          f->paramDeclarations.size() == 1);
    const auto& items = f->body->items;
    const auto* zero = as<ast::CaseLabel>(items[0]);
    const auto* one = zero ? as<ast::CaseLabel>(zero->body) : nullptr;
    const auto* two = as<ast::CaseLabel>(items[1]);
    CHECK(one && as<ast::ExprStmt>(one->body) && two &&
          as<ast::ExprStmt>(two->body));
    const auto* l = as<ast::Label>(items[2]);
    const auto* m = as<ast::Label>(items[4]);
    const auto* last = as<ast::DefaultLabel>(items[6]);
    CHECK(l && !l->body && as<ast::Declaration>(items[3]) && m && !m->body &&
          as<ast::Declaration>(items[5]) && last &&
          as<ast::ReturnStmt>(last->body));
    const auto* h = as<ast::FunctionDef>(unit->items[1]);
    CHECK(h && !h->specifiers && h->declarator->name == "h");
    const auto* pair = as<ast::Declaration>(unit->items[2]);
    REQUIRE(pair && pair->declarators.size() == 2);
    const auto* pointer = pair->declarators[0]->declarator;
    const auto* suffix = pointer->suffixes.size() == 1
                             ? as<ast::FunctionSuffix>(pointer->suffixes[0])
                             : nullptr;
    CHECK(pointer->nested && pointer->attributes.empty() && suffix &&
          suffix->attributes.size() == 1 &&
          pair->declarators[1]->declarator->attributes.size() == 1);
    const auto* wide = as<ast::Declaration>(unit->items[3]);
    const auto* type = wide && wide->specifiers->types.size() == 1
                           ? as<ast::BuiltinType>(wide->specifiers->types[0])
                           : nullptr;
    CHECK(type && type->keywords.size() == 3 && type->bitWidth);
  }
  // A label owns a call and a product, and stands alone before a declarator.
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "void f(void) { a: g(x, y); b: T * x; c: T (*p)(int); d: T * sizeof; "
        "case 1: T (alignof); e: T x, y; }");
    const auto* unit = as<ast::TranslationUnit>(result.value);
    REQUIRE(unit && unit->items.size() == 1);
    const auto* f = as<ast::FunctionDef>(unit->items[0]);
    REQUIRE(f && f->body && f->body->items.size() == 10);
    const auto& items = f->body->items;
    const auto* a = as<ast::Label>(items[0]);
    const auto* b = as<ast::Label>(items[1]);
    CHECK(a && as<ast::ExprStmt>(a->body) && b && as<ast::ExprStmt>(b->body));
    const auto* c = as<ast::Label>(items[2]);
    const auto* e = as<ast::Label>(items[8]);
    CHECK(c && !c->body && as<ast::Declaration>(items[3]) && e && !e->body &&
          as<ast::Declaration>(items[9]));
    // A reserved word is no operand here: the validator reports it.
    const auto* d = as<ast::Label>(items[4]);
    const auto* star = as<ast::AmbiguousStmt>(items[5]);
    CHECK(d && !d->body && star && star->form == "*" &&
          star->rightName == "sizeof");
    const auto* one = as<ast::CaseLabel>(items[6]);
    const auto* paren = as<ast::AmbiguousStmt>(items[7]);
    CHECK(one && !one->body && paren && paren->form == "(" &&
          paren->rightName == "alignof");
  }
  // The label of a branch or of a loop's body also stands alone.
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "void f(void) { do l: while (a); if (a) m: else b; "
        "if (a) n: x = 1; else g(); }");
    const auto* unit = as<ast::TranslationUnit>(result.value);
    REQUIRE(unit && unit->items.size() == 1);
    const auto* f = as<ast::FunctionDef>(unit->items[0]);
    REQUIRE(f && f->body && f->body->items.size() == 3);
    const auto* loop = as<ast::DoStmt>(f->body->items[0]);
    const auto* l = loop ? as<ast::Label>(loop->body) : nullptr;
    const auto* bare = as<ast::IfStmt>(f->body->items[1]);
    const auto* m = bare ? as<ast::Label>(bare->thenBranch) : nullptr;
    const auto* owner = as<ast::IfStmt>(f->body->items[2]);
    const auto* n = owner ? as<ast::Label>(owner->thenBranch) : nullptr;
    CHECK(l && !l->body && m && !m->body && bare->elseBranch);
    CHECK(n && as<ast::ExprStmt>(n->body) && owner->elseBranch);
  }
  for (const auto source : {"void f(void) { switch(0) { case 0: default: } }",
                            "typedef int T; void f(void) { label: T x; "
                            "switch(0) { case 0: T y; default: } }"}) {
    cursiv::test::expectCleanParse(*parser, source, source);
  }
}
}  // namespace audit_regressions
