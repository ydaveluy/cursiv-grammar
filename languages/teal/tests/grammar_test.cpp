#include "audit_regressions.hpp"
#include "interface_cases.hpp"
// The teal grammar end to end: every example parses clean, and a few real
// field values are read back so a converter that silently misfires would
// not pass unnoticed.

#include <deque>
#include <memory>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "teal/ast.hpp"
#include "teal/generated/Teal/Module.hpp"

namespace {

namespace ast = teal::ast;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      teal::generated::Teal::createParser();
  return *p;
}

template <class T>
T* as(cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<T*>(n)
             : nullptr;
}

// Every `typ` is a `UnionType`, even a single base type: unwrap the trivial
// case to read the base type a test cares about.
ast::Type* base(ast::Type* t) {
  ast::UnionType* const u = as<ast::UnionType>(t);
  return (u != nullptr && u->alternatives.size() == 1) ? u->alternatives[0] : t;
}

// The document outlives the tree: a `string_view` member points into the
// source, so a composed document must live past the `ParseResult` that
// points into it.
const std::string& kept(std::string text) {
  static std::deque<std::string> documents;
  documents.push_back(std::move(text));
  return documents.back();
}

cursiv::ParseResult parse(std::string_view text) {
  return engine().parse(text, cursiv::kNoCancel);
}

const char* const kExamples[] = {
    "arrays.tl",
    "cli.tl",
    "enums.tl",
    "functions.tl",
};

// This port's own documents: nested record types, map/array/union types,
// generics, `is`/`as`, `global`, attribs, `goto`, bitwise, a shebang --
// none of it the corpus exercises.
const char* const kOwnDocs[] = {
    "types.tl",
    "kitchen_sink.tl",
    "shebang.tl",
};

void every_example_parses_clean() {
  for (const char* const name : kExamples) {
    const std::string text =
        cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/" + name);
    CHECK(!text.empty());
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(engine(), kept(text));

    ast::Block* const root = as<ast::Block>(r.value);
    CHECK(root != nullptr);
  }
  for (const char* const name : kOwnDocs) {
    const std::string text =
        cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/" + name);
    CHECK(!text.empty());
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(engine(), kept(text));

    ast::Block* const root = as<ast::Block>(r.value);
    CHECK(root != nullptr);
  }
}

// `local values: {number}` then `local names = {"John", ...}`: an array
// type read back, and a string table read back.
void arrays_example_values() {
  const std::string text =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/arrays.tl");
  const cursiv::ParseResult r = parse(kept(text));
  ast::Block* const root = as<ast::Block>(r.value);
  REQUIRE(root != nullptr && root->statements.size() == 2);

  ast::LocalAttrAssignStat* const values =
      as<ast::LocalAttrAssignStat>(root->statements[0]);
  CHECK(values != nullptr && values->vars.size() == 1 &&
        values->vars[0]->name == "values");
  CHECK(values != nullptr && values->types.size() == 1);
  ast::UnionType* const typ = values != nullptr && !values->types.empty()
                                  ? as<ast::UnionType>(values->types[0])
                                  : nullptr;
  CHECK(typ != nullptr && typ->alternatives.size() == 1);
  ast::ArrayType* const arr = typ != nullptr && !typ->alternatives.empty()
                                  ? as<ast::ArrayType>(typ->alternatives[0])
                                  : nullptr;
  ast::PrimitiveType* const elem =
      arr != nullptr ? as<ast::PrimitiveType>(base(arr->element)) : nullptr;
  CHECK(elem != nullptr && elem->kind == "number");

  ast::LocalAttrAssignStat* const names =
      as<ast::LocalAttrAssignStat>(root->statements[1]);
  CHECK(names != nullptr && names->vars.size() == 1 &&
        names->vars[0]->name == "names");
  CHECK(names != nullptr && names->values.size() == 1);
  ast::TableExpr* const table = names != nullptr && !names->values.empty()
                                    ? as<ast::TableExpr>(names->values[0])
                                    : nullptr;
  CHECK(table != nullptr && table->fields.size() == 4);
  if (table != nullptr && table->fields.size() == 4) {
    const char* const want[4] = {"John", "Paul", "George", "Ringo"};
    for (std::size_t i = 0; i < 4; ++i) {
      ast::StringExpr* const s = as<ast::StringExpr>(table->fields[i]->value);
      CHECK(s != nullptr && s->value == want[i]);
    }
  }
}

// `local Direction = enum "north" "south" "east" "west" end`: the string
// values, unquoted, in order.
void enums_example_values() {
  const std::string text =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/enums.tl");
  const cursiv::ParseResult r = parse(kept(text));
  ast::Block* const root = as<ast::Block>(r.value);
  REQUIRE(root != nullptr && root->statements.size() == 1);

  ast::LocalNewTypeStat* const stat =
      as<ast::LocalNewTypeStat>(root->statements[0]);
  CHECK(stat != nullptr && stat->name == "Direction");
  ast::EnumNewType* const en =
      stat != nullptr ? as<ast::EnumNewType>(stat->value) : nullptr;
  CHECK(en != nullptr && en->values.size() == 4);
  if (en != nullptr && en->values.size() == 4) {
    CHECK(en->values[0] == "north" && en->values[1] == "south" &&
          en->values[2] == "east" && en->values[3] == "west");
  }
}

// `local type Comparator = function<T>(T, T): boolean` then a generic
// function reading a generic type back as its parameter.
void functions_example_values() {
  const std::string text =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/functions.tl");
  const cursiv::ParseResult r = parse(kept(text));
  ast::Block* const root = as<ast::Block>(r.value);
  REQUIRE(root != nullptr && root->statements.size() == 2);

  ast::LocalNewTypeStat* const cmp =
      as<ast::LocalNewTypeStat>(root->statements[0]);
  CHECK(cmp != nullptr && cmp->name == "Comparator");
  ast::AliasNewType* const alias =
      cmp != nullptr ? as<ast::AliasNewType>(cmp->value) : nullptr;
  ast::FunctionSigType* const sig =
      alias != nullptr ? as<ast::FunctionSigType>(base(alias->type)) : nullptr;
  CHECK(sig != nullptr);
  if (sig != nullptr) {
    CHECK(sig->typeParams != nullptr && sig->typeParams->names.size() == 1 &&
          sig->typeParams->names[0] == "T");
    CHECK(sig->params.size() == 2);
    CHECK(sig->rets != nullptr && sig->rets->types.size() == 1);
    ast::PrimitiveType* const ret =
        sig->rets != nullptr && !sig->rets->types.empty()
            ? as<ast::PrimitiveType>(base(sig->rets->types[0]))
            : nullptr;
    CHECK(ret != nullptr && ret->kind == "boolean");
  }

  ast::LocalFuncStat* const mysort =
      as<ast::LocalFuncStat>(root->statements[1]);
  CHECK(mysort != nullptr && mysort->name == "mysort");
  ast::FuncBody* const body = mysort != nullptr ? mysort->body : nullptr;
  CHECK(body != nullptr && body->typeParams != nullptr &&
        body->typeParams->names.size() == 1 &&
        body->typeParams->names[0] == "A");
  CHECK(body != nullptr && body->params.size() == 2);
  if (body != nullptr && body->params.size() == 2) {
    CHECK(body->params[0]->name == "arr");
    ast::ArrayType* const argArr =
        as<ast::ArrayType>(base(body->params[0]->type));
    ast::NamedType* const elem =
        argArr != nullptr ? as<ast::NamedType>(base(argArr->element)) : nullptr;
    CHECK(elem != nullptr && elem->name == "A");

    CHECK(body->params[1]->name == "cmp");
    ast::NamedType* const cmpType =
        as<ast::NamedType>(base(body->params[1]->type));
    CHECK(cmpType != nullptr && cmpType->name == "Comparator");
    CHECK(cmpType != nullptr && cmpType->typeArgs != nullptr &&
          cmpType->typeArgs->names.size() == 1 &&
          cmpType->typeArgs->names[0] == "A");
  }
  // The body is one comment and nothing else.
  CHECK(body != nullptr && body->body != nullptr &&
        body->body->statements.empty());
}

// `^` binds tighter than a unary operator, but a unary operand may itself
// hold a `^` chain: `-2^2` is `-(2^2)`.
void pow_against_unary() {
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(engine(), kept("local x = -2^2\n"));

  ast::Block* const root = as<ast::Block>(r.value);
  REQUIRE(root != nullptr && root->statements.size() == 1);
  ast::LocalAttrAssignStat* const s =
      as<ast::LocalAttrAssignStat>(root->statements[0]);
  CHECK(s != nullptr && s->values.size() == 1);
  ast::UnaryExpr* const neg = s != nullptr && !s->values.empty()
                                  ? as<ast::UnaryExpr>(s->values[0])
                                  : nullptr;
  CHECK(neg != nullptr && neg->op == ast::UnOp::neg);
  ast::BinaryExpr* const pow =
      neg != nullptr ? as<ast::BinaryExpr>(neg->operand) : nullptr;
  CHECK(pow != nullptr && pow->op == ast::BinOp::pow);
}

// `x is number` reads a bare name and a type; `x as number` wraps the
// expression it follows and binds tighter than every other operator.
void is_and_as() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(), kept("local y = x is number\nlocal z = 1 + x as number\n"));

  ast::Block* const root = as<ast::Block>(r.value);
  REQUIRE(root != nullptr && root->statements.size() == 2);

  ast::LocalAttrAssignStat* const y =
      as<ast::LocalAttrAssignStat>(root->statements[0]);
  ast::IsExpr* const isExpr = y != nullptr && !y->values.empty()
                                  ? as<ast::IsExpr>(y->values[0])
                                  : nullptr;
  CHECK(isExpr != nullptr && isExpr->name == "x");
  ast::PrimitiveType* const isType =
      isExpr != nullptr ? as<ast::PrimitiveType>(base(isExpr->type)) : nullptr;
  CHECK(isType != nullptr && isType->kind == "number");

  ast::LocalAttrAssignStat* const z =
      as<ast::LocalAttrAssignStat>(root->statements[1]);
  ast::BinaryExpr* const add = z != nullptr && !z->values.empty()
                                   ? as<ast::BinaryExpr>(z->values[0])
                                   : nullptr;
  CHECK(add != nullptr && add->op == ast::BinOp::add);
  ast::AsExpr* const asExpr =
      add != nullptr ? as<ast::AsExpr>(add->right) : nullptr;
  CHECK(asExpr != nullptr);
}

// A type word declares the name right after it, and is a name itself anywhere
// else; `global` does the same for the variables of a statement.
void words_before_a_name() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(), kept("local type Pair = {shapes.Point, string}\n"
                     "local type Point = require(\"shapes\").Point\n"
                     "global type --[[later]] Shape\n"
                     "global type, enum = 1, 2\n"
                     "global a\n"
                     "global = a\n"
                     "local type -- Pair\n"));

  ast::Block* const root = as<ast::Block>(r.value);
  REQUIRE(root != nullptr && root->statements.size() == 7);
  const auto alias = [&](std::size_t i, std::string_view name) {
    const auto* const stat = as<ast::LocalNewTypeStat>(root->statements[i]);
    CHECK(stat != nullptr && stat->name == name);
    const auto* const value =
        stat != nullptr ? as<ast::AliasNewType>(stat->value) : nullptr;
    return value != nullptr ? value->type : nullptr;
  };
  const auto* const pair = as<ast::TupleType>(base(alias(0, "Pair")));
  CHECK(pair != nullptr && pair->elements.size() == 2);
  const auto* const point = pair != nullptr && pair->elements.size() == 2
                                ? as<ast::NamedType>(base(pair->elements[0]))
                                : nullptr;
  CHECK(point != nullptr && point->name == "shapes.Point");
  const auto* const required = as<ast::RequiredType>(alias(1, "Point"));
  CHECK(required != nullptr && required->module == "shapes" &&
        required->path.size() == 1 && required->path[0] == "Point");

  const auto* const later = as<ast::GlobalAssignStat>(root->statements[2]);
  CHECK(later != nullptr && later->name == "Shape" && later->value == nullptr);
  const auto* const words = as<ast::GlobalAttrAssignStat>(root->statements[3]);
  CHECK(words != nullptr && words->vars.size() == 2 &&
        words->vars[0]->name == "type" && words->vars[1]->name == "enum" &&
        words->values.size() == 2);
  const auto* const a = as<ast::GlobalAttrStat>(root->statements[4]);
  CHECK(a != nullptr && a->vars.size() == 1 && a->types.empty());
  const auto* const assign = as<ast::AssignStat>(root->statements[5]);
  const auto* const target = assign != nullptr && assign->targets.size() == 1
                                 ? as<ast::NameExpr>(assign->targets[0])
                                 : nullptr;
  CHECK(target != nullptr && target->name == "global");
  const auto* const type = as<ast::LocalAttrAssignStat>(root->statements[6]);
  CHECK(type != nullptr && type->vars.size() == 1 &&
        type->vars[0]->name == "type");

  for (const char* const refused :
       {"local type\nx = 1", "local record\nf()", "local x = record",
        "global x = interface.y"})
    CHECK(!parse(refused).diagnostics.empty());
}

// A `(` on the same line calls the expression before it. On a new line it
// opens the next statement, or the next field of a table; after `f:g` it is the
// call. A table on the next line calls an expression, but no type.
void calls_and_line_ends() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(), kept("x = f (a)\n(b)()\n"
                     "y = {f --\n(a), (b)}\n"
                     "z = f\n'a'\n"
                     "w = f\r(a)()\n"
                     "v = f:g\n(a)()\n"
                     "u = f\n{}.a()\n"
                     "local type X = A\n{}.a()\n"));

  ast::Block* const root = as<ast::Block>(r.value);
  REQUIRE(root != nullptr && root->statements.size() == 9);
  const auto value = [&](std::size_t i) {
    const auto* const stat = as<ast::AssignStat>(root->statements[i]);
    return stat != nullptr && stat->values.size() == 1 ? stat->values[0]
                                                       : nullptr;
  };
  const auto* const call = as<ast::CallExpr>(value(0));
  CHECK(call != nullptr && as<ast::NameExpr>(call->callee) != nullptr);
  const auto* const next = as<ast::CallStat>(root->statements[1]);
  const auto* const nextCall =
      next != nullptr ? as<ast::CallExpr>(next->call) : nullptr;
  CHECK(nextCall != nullptr && as<ast::ParenExpr>(nextCall->callee) != nullptr);
  const auto* const table = as<ast::TableExpr>(value(2));
  CHECK(table != nullptr && table->fields.size() == 3);
  CHECK(as<ast::CallExpr>(value(3)) != nullptr);
  for (const std::size_t i : {4, 5, 6})
    CHECK(as<ast::CallExpr>(value(i)) != nullptr);
  const auto* const type = as<ast::LocalNewTypeStat>(root->statements[7]);
  const auto* const alias =
      type != nullptr ? as<ast::AliasNewType>(type->value) : nullptr;
  CHECK(alias != nullptr && as<ast::NamedType>(base(alias->type)) != nullptr);
  const auto* const last = as<ast::CallStat>(root->statements[8]);
  const auto* const field =
      last != nullptr && last->call != nullptr
          ? as<ast::FieldExpr>(as<ast::CallExpr>(last->call)->callee)
          : nullptr;
  CHECK(field != nullptr && as<ast::TableExpr>(field->object) != nullptr);

  for (const char* const refused : {"x = f(a).b = 1", "x = (f\n(a))"})
    CHECK(!parse(refused).diagnostics.empty());
}

// `name?` in a declaration and in a function type, `...?`, and the two
// variadic forms of a function type.
void optional_and_variadic_parameters() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(), kept("local function f(a?: number, ...?: any) end\n"
                     "local g: function(b?: number, ? string, ...: any)\n"
                     "local h: function(number...): (number...)\n"));

  ast::Block* const root = as<ast::Block>(r.value);
  REQUIRE(root != nullptr && root->statements.size() == 3);
  const auto* const f = as<ast::LocalFuncStat>(root->statements[0]);
  REQUIRE(f != nullptr && f->body->params.size() == 1);
  CHECK(f->body->params[0]->optional && f->body->vararg &&
        f->body->varargOptional && f->body->varargType != nullptr);
  const auto signature = [&](std::size_t i) -> ast::FunctionSigType* {
    const auto* const stat = as<ast::LocalAttrAssignStat>(root->statements[i]);
    return stat != nullptr && stat->types.size() == 1
               ? as<ast::FunctionSigType>(base(stat->types[0]))
               : nullptr;
  };
  const auto* const g = signature(1);
  REQUIRE(g != nullptr && g->params.size() == 2);
  CHECK(g->params[0]->optional && g->params[0]->name == "b");
  CHECK(g->params[1]->optional && g->params[1]->name.empty());
  CHECK(g->vararg && g->varargType != nullptr);
  const auto* const h = signature(2);
  REQUIRE(h != nullptr && h->params.size() == 1);
  CHECK(h->vararg && h->varargType == nullptr && !h->params[0]->optional);
  CHECK(h->rets != nullptr && h->rets->vararg);
  for (const char* const refused :
       {"local x: function(...)", "local x: function(...: any, number)",
        "local x: function(number?)", "local x: function(): (...)"})
    CHECK(!parse(refused).diagnostics.empty());
}

// `function` alone is the type of any function; a `(` after it opens a
// signature.
void bare_function_type() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(), kept("local f: function\nlocal g: {function} | number\n"
                     "local h = f is function and y as function (z)\n"
                     "local function i(a: function, b?: function): function\n"
                     "end\n"));
  ast::Block* const root = as<ast::Block>(r.value);
  REQUIRE(root != nullptr && root->statements.size() == 4);
  const auto* const f = as<ast::LocalAttrAssignStat>(root->statements[0]);
  REQUIRE(f != nullptr && f->types.size() == 1);
  const auto* const any = as<ast::PrimitiveType>(base(f->types[0]));
  CHECK(any != nullptr && any->kind == "function");
  std::size_t bare = 0, signatures = 0;
  for (const auto* node : r.nodes()) {
    if (const auto* type = cursiv::ast_cast<ast::PrimitiveType>(node))
      bare += type->kind == "function";
    signatures += cursiv::ast_cast<ast::FunctionSigType>(node) != nullptr;
  }
  CHECK(bare == 6 && signatures == 1);
  CHECK(!parse("local f: function\n(g)()\n").diagnostics.empty());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  teal_interfaces::run();
  every_example_parses_clean();
  arrays_example_values();
  enums_example_values();
  functions_example_values();
  pow_against_unary();
  is_and_as();
  words_before_a_name();
  calls_and_line_ends();
  optional_and_variadic_parameters();
  bare_function_type();
  return cursiv::test::report("teal_grammar_test");
}
