#pragma once
#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "pascal/CoreServices.hpp"
#include "pascal/ast.hpp"
namespace native_regressions {
template <class T>
const T* as(const cursiv::AstNode* n) {
  return cursiv::ast_cast<T>(n);
}
inline void run(const pascal::PascalCoreServices& services) {
  namespace ast = pascal::ast;
  const auto& parser = *services.parser;
  struct Case {
    const char* name;
    const char* text;
  };
  const Case cases[] = {
      {"underscore", R"PASCAL(program demo;
var _x:integer;
begin
_x:=42; writeln(_x);
end.
)PASCAL"},
      {"escaped-keyword", R"PASCAL(program demo;
var &begin:integer;
begin
&begin:=2; writeln(&begin);
end.
)PASCAL"},
      {"radix", R"PASCAL(program demo;

begin
writeln($FF,' ',%101,' ',&17);
end.
)PASCAL"},
      {"max-uint", R"PASCAL(program demo;

begin
writeln(18446744073709551615);
end.
)PASCAL"},
      {"real-spelling", R"PASCAL(program demo;

begin
writeln(1.25E+02:0:2);
end.
)PASCAL"},
      {"charcodes", R"PASCAL(program demo;

begin
writeln('A'#13#10#$42#&103#%1000100'Z');
end.
)PASCAL"},
      {"charcode-unicode", R"PASCAL(program demo;

begin
writeln(ord(#$1F600[1]));
end.
)PASCAL"},
      {"quote-escape", R"PASCAL(program demo;

begin
writeln('don''t');
end.
)PASCAL"},
      {"line-comment", R"PASCAL(program demo;

begin
// comment
writeln(42);
end.
)PASCAL"},
      {"nested-comment", R"PASCAL({$mode objfpc}
program demo;

begin
(* outer (* nested *) end *) writeln(42);
end.
)PASCAL"},
      {"constant-expression", R"PASCAL(program demo;
const x=1+2*3;
begin
writeln(x);
end.
)PASCAL"},
      {"empty-call", R"PASCAL(program demo;
function f():integer; begin f:=42; end;
begin
writeln(f());
end.
)PASCAL"},
      {"qualified-call", R"PASCAL(program demo;

begin
System.Writeln(42);
end.
)PASCAL"},
      {"parenthesized-postfix", R"PASCAL(program demo;
var a:array[1..2] of integer;
begin
writeln((a)[1]);
end.
)PASCAL"},
      {"address-field", R"PASCAL(program demo;
type rec=record a:integer; end; var r:rec; p:pointer;
begin
p:=@r.a; writeln(p<>nil);
end.
)PASCAL"},
      {"shadow-chr", R"PASCAL(program demo;
function chr(x:integer):integer; begin chr:=x+1; end;
begin
writeln(chr(1));
end.
)PASCAL"},
      {"shadow-true", R"PASCAL(program demo;
var true:integer;
begin
true:=2; writeln(true);
end.
)PASCAL"},
      {"recursive-prefix", R"PASCAL(program demo;

begin
writeln(- -1,' ',not not true);
end.
)PASCAL"},
      {"bit-precedence", R"PASCAL(program demo;

begin
writeln(1 shl 2 + 1 xor 3 and 1);
end.
)PASCAL"},
      {"constant-range", R"PASCAL(program demo;
const n=1+2; type arr=array[1..n] of integer; var a:arr;
begin
writeln(sizeof(a));
end.
)PASCAL"},
      {"empty-record", R"PASCAL(program demo;
type rec=record end; var r:rec;
begin

end.
)PASCAL"},
      {"record-trailing", R"PASCAL(program demo;
type rec=record a:integer; end; var r:rec;
begin
r.a:=42;
end.
)PASCAL"},
      {"variant-empty", R"PASCAL(program demo;
type rec=record case integer of 0:(); 1:(a:integer;); end;
begin

end.
)PASCAL"},
      {"case-trailing", R"PASCAL(program demo;

begin
case 1 of 1:writeln(1); end;
end.
)PASCAL"},
      {"case-range", R"PASCAL(program demo;

begin
case 2 of 1..3:writeln(2); else writeln(0); end;
end.
)PASCAL"},
      {"case-else-no-semicolon", R"PASCAL(program demo;

begin
case 1 of 1:writeln(1) else writeln(2) end;
end.
)PASCAL"},
      {"open-array", R"PASCAL({$mode objfpc}
program demo;
procedure p(const a:array of integer); begin writeln(length(a)); end;
begin
p([1,2,3]);
end.
)PASCAL"},
      {"dynamic-array", R"PASCAL({$mode objfpc}
program demo;
var a:array of integer;
begin
setlength(a,2);
end.
)PASCAL"},
      {"param-kinds", R"PASCAL({$mode objfpc}
program demo;
var a,b:integer; procedure p(const x:integer; out y:integer); begin y:=x; end;
begin
p(a,b);
end.
)PASCAL"},
      {"untyped-param", R"PASCAL(program demo;
procedure p(var x); begin end;
begin

end.
)PASCAL"},
      {"forward", R"PASCAL(program demo;
procedure p; forward; procedure p; begin end;
begin
p;
end.
)PASCAL"},
      {"procedure-type", R"PASCAL(program demo;
type callback=procedure; var p:callback; procedure f; begin end;
begin
p:=@f; p();
end.
)PASCAL"},
      {"unit-empty", R"PASCAL(unit testunit; interface implementation end.
)PASCAL"},
      {"unit-functions",
       R"PASCAL(unit testunit; interface function f():integer; implementation function f():integer; begin f:=42; end; end.
)PASCAL"},
      {"unit-init-final",
       R"PASCAL(unit testunit; interface implementation initialization writeln(1); finalization writeln(2); end.
)PASCAL"},
      {"unit-old-init",
       R"PASCAL(unit testunit; interface implementation begin writeln(1); end.
)PASCAL"},
      {"implicit-program", R"PASCAL(begin writeln(42); end.
)PASCAL"},
      {"for-in", R"PASCAL({$mode objfpc}
program demo;
var i:integer;
begin
for i in [1,2,3] do writeln(i);
end.
)PASCAL"},
      {"break-continue", R"PASCAL({$mode objfpc}
program demo;

begin
while true do begin break; continue; end;
end.
)PASCAL"},
      {"proc-parameter", R"PASCAL({$mode iso}
program demo; procedure p(procedure f); begin f; end; procedure q; begin end; begin p(q); end.
)PASCAL"},
      {"typed-constant",
       R"PASCAL(program demo; const x:integer=42; begin writeln(x); end.
)PASCAL"},
      {"wide-decimal",
       R"PASCAL(program p; begin writeln(18446744073709551616); end.
)PASCAL"},
  };
  for (const auto& c : cases) {
    const std::string text = c.text;
    const auto r = cursiv::test::expectCleanParse(parser, text);
    bool parents = r.value != nullptr;
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        parents = false;
        return;
      }
      services.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &n;
            self(self, child);
          });
    };
    if (r.value) walk(walk, *r.value);
    parents &= seen.size() == r.nodes().size();
    const auto validation = cursiv::test::validationHelper(services, text);

    REQUIRE(parents);
    CHECK(validation.diagnostics.empty());
  }

  // A `case` has at least one arm.
  for (const char* const text :
       {"program t; var x:integer; begin case x of end; end.",
        "program t; var x:integer; begin case x of ; end; end."})
    CHECK(!parser.parse(text, cursiv::kNoCancel).diagnostics.empty());

  const auto block = [](const cursiv::ParseResult& r) {
    const auto* p = as<ast::Program>(r.value);
    return p ? as<ast::CompoundStmt>(p->block->body) : nullptr;
  };
  const auto argument = [&](const cursiv::ParseResult& r,
                            std::size_t i = 0) -> const ast::Expr* {
    const auto* b = block(r);
    const auto* s = b && !b->statements.empty()
                        ? as<ast::ExprStmt>(b->statements[0])
                        : nullptr;
    const auto* c = s ? as<ast::CallExpr>(s->value) : nullptr;
    return c && i < c->args.size() ? c->args[i]->value : nullptr;
  };
  for (const auto* invalid :
       {"program if; begin end.", "program p; var BeGiN:integer; begin end.",
        "program p; const while=1; begin end."}) {
    const auto result = parser.parse(invalid, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "program p; var ifx,&if:integer; begin ifx:=1; &if:=ifx; end.");
    const auto* program = as<ast::Program>(result.value);
    const auto* decl = program && !program->block->decls.empty()
                           ? as<ast::VarDecl>(program->block->decls[0])
                           : nullptr;
    CHECK(decl && decl->names.size() == 2 && decl->names[0] == "ifx" &&
          decl->names[1] == "if");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "program p; begin writeln(+2 ** 3 ** 2,-2 ** 2); end.");
    const auto* power = as<ast::BinaryExpr>(argument(result));
    const auto* first = power ? as<ast::BinaryExpr>(power->left) : nullptr;
    const auto* positive = first ? as<ast::UnaryExpr>(first->left) : nullptr;
    const auto* negative = as<ast::UnaryExpr>(argument(result, 1));
    const auto* negativePower =
        negative ? as<ast::BinaryExpr>(negative->operand) : nullptr;
    CHECK(power && power->op == "**" && first && first->op == "**" &&
          positive && positive->op == "+" && positive->parent == first &&
          negative && negative->op == "-" && negativePower &&
          negativePower->op == "**" && negativePower->parent == negative);
  }
  {
    const std::string text =
        "program p; begin writeln($FF,%101,&17,18446744073709551615,1.25E+02); "
        "end.";
    const auto r = parser.parse(text, cursiv::kNoCancel);
    const char* integers[] = {"$FF", "%101", "&17", "18446744073709551615"};
    for (std::size_t i = 0; i < 4; ++i) {
      const auto* n = as<ast::NumberLit>(argument(r, i));
      CHECK(n && n->spelling == integers[i]);
    }
    const auto* real = as<ast::NumberLit>(argument(r, 4));
    CHECK(real && real->spelling == "1.25E+02");
  }
  {
    const std::string text = "program p; begin writeln('A'#13#10#$42'Z'); end.";
    const auto r = parser.parse(text, cursiv::kNoCancel);
    const auto* s = as<ast::StringLit>(argument(r));
    CHECK(s && s->spelling == "'A'#13#10#$42'Z'");
  }
  {
    const std::string text = "program p; const n=1+2*3; begin end.";
    const auto r = parser.parse(text, cursiv::kNoCancel);
    const auto* p = as<ast::Program>(r.value);
    const auto* c = p ? as<ast::ConstDecl>(p->block->decls[0]) : nullptr;
    const auto* add = c ? as<ast::BinaryExpr>(c->value) : nullptr;
    const auto* mul = add ? as<ast::BinaryExpr>(add->right) : nullptr;
    CHECK(c && c->name == "n" && add && add->op == "+" && mul &&
          mul->op == "*" && mul->parent == add);
  }
  {
    const std::string text = "program p; begin System.Writeln(); end.";
    const auto r = parser.parse(text, cursiv::kNoCancel);
    const auto* b = block(r);
    const auto* s = b ? as<ast::ExprStmt>(b->statements[0]) : nullptr;
    const auto* c = s ? as<ast::CallExpr>(s->value) : nullptr;
    const auto* f = c ? as<ast::FieldExpr>(c->callee) : nullptr;
    const auto* n = f ? as<ast::NameExpr>(f->object) : nullptr;
    CHECK(c && c->args.empty() && f && f->field == "Writeln" && n &&
          n->name == "System" && f->parent == c && n->parent == f);
  }
  {
    const std::string text = "program p; begin p:=@r.a; end.";
    const auto r = parser.parse(text, cursiv::kNoCancel);
    const auto* b = block(r);
    const auto* a = b ? as<ast::AssignStmt>(b->statements[0]) : nullptr;
    const auto* u = a ? as<ast::UnaryExpr>(a->value) : nullptr;
    CHECK(u && u->op == "@" && as<ast::FieldExpr>(u->operand));
  }
  {
    const std::string text =
        "unit u; interface function f():integer; implementation function "
        "f():integer; begin f:=42; end; initialization writeln(1); "
        "finalization writeln(2); end.";
    const auto r = parser.parse(text, cursiv::kNoCancel);
    const auto* u = as<ast::Unit>(r.value);
    const auto* signature = u && u->interfaceDecls.size() == 1
                                ? as<ast::FuncDecl>(u->interfaceDecls[0])
                                : nullptr;
    const auto* definition = u && u->implementationDecls.size() == 1
                                 ? as<ast::FuncDecl>(u->implementationDecls[0])
                                 : nullptr;
    CHECK(u && u->name.size() == 1 && u->name[0] == "u" && signature &&
          !signature->body && definition && definition->body &&
          !u->initialization.empty() && !u->finalization.empty() &&
          signature->parent == u && definition->parent == u);
  }
  {
    const std::string text =
        "program p; begin writeln(1 shl 2 + 1 xor 3 and 1); end.";
    const auto r = parser.parse(text, cursiv::kNoCancel);
    const auto* x = as<ast::BinaryExpr>(argument(r));
    const auto* a = x ? as<ast::BinaryExpr>(x->left) : nullptr;
    const auto* s = a ? as<ast::BinaryExpr>(a->left) : nullptr;
    const auto* n = x ? as<ast::BinaryExpr>(x->right) : nullptr;
    CHECK(x && x->op == "xor" && a && a->op == "+" && s && s->op == "shl" &&
          n && n->op == "and");
  }
  {
    const std::string text =
        "program p; var &begin:integer; begin &begin:=2; "
        "writeln(true,chr(x+1)); end.";
    const auto r = parser.parse(text, cursiv::kNoCancel);
    const auto* p = as<ast::Program>(r.value);
    const auto* v = p ? as<ast::VarDecl>(p->block->decls[0]) : nullptr;
    const auto* b = block(r);
    const auto* s = b && b->statements.size() > 1
                        ? as<ast::ExprStmt>(b->statements[1])
                        : nullptr;
    const auto* c = s ? as<ast::CallExpr>(s->value) : nullptr;
    const auto* t = c && c->args.size() == 2
                        ? as<ast::NameExpr>(c->args[0]->value)
                        : nullptr;
    const auto* chr = c && c->args.size() == 2
                          ? as<ast::CallExpr>(c->args[1]->value)
                          : nullptr;
    const auto* name = chr ? as<ast::NameExpr>(chr->callee) : nullptr;
    CHECK(v && v->names.size() == 1 && v->names[0] == "begin" && t &&
          t->name == "true" && name && name->name == "chr");
  }
  // A comment holds others of its kind. One that is not closed after the
  // program is read as a comment up to the end of the text.
  {
    const std::string text =
        "program p; begin f(1{}, 2{a{b}c{{d}}e}(**)(*(*b*){*)); g end.";
    const auto r = cursiv::test::expectCleanParse(parser, text, text);
    const auto* call = as<ast::ExprStmt>(block(r)->statements[0]);
    const auto* c = call ? as<ast::CallExpr>(call->value) : nullptr;
    CHECK(c && c->args.size() == 2 && block(r)->statements.size() == 2);
    std::string hidden;
    for (cursiv::NodeId id = 0; id < r.cst().size(); ++id)
      if (r.cst()[id].isHidden()) hidden += std::string(r.cst().text(id)) + "|";
    CHECK(hidden == "{}|{a{b}c{{d}}e}|(**)|(*(*b*){*)|");
  }
  for (const std::string comment : {"{a", "(*a", "{a{b}c", "(*a(*b*)c"}) {
    const std::string program = "program p; begin end.";
    const std::string text = program + comment;
    const auto r = parser.parse(text, cursiv::kNoCancel);
    CHECK(r.diagnostics.size() == 1 &&
          r.diagnostics[0].kind == cursiv::DiagnosticKind::Replaced &&
          r.diagnostics[0].begin == program.size() &&
          r.diagnostics[0].end == text.size());
  }
  for (const char* text :
       {"program p; begin writeln('a\nb'); end.",
        "program p; begin writeln(#1114112); end.",
        "program p; begin 1:=2; end.", "program p; begin 1+2; end."}) {
    cursiv::test::expectCleanParse(parser, text, text);
    const auto validation = cursiv::test::validationHelper(services, text);
    CHECK(!validation.diagnostics.empty());
  }
}
}  // namespace native_regressions
