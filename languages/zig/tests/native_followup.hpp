#pragma once
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "zig/ast.hpp"
namespace zig_native_followup {
template <class Services>
void run(const Services& services) {
  namespace ast = zig::ast;
  const auto& parser = *services.parser;
  for (const auto* source : {"fn f(x: u8, y: u8) void {g(x, y);}",
                             "fn f(x: u8, y: u8,) void {g(x, y,);}",
                             "fn f(x: u8, y: u8,) void {g(@as(u8, x,), "
                             "switch(y){0=>1,else=>2,},);}"}) {
    const auto parsed = cursiv::test::expectCleanParse(parser, source);
    unsigned functions = 0, calls = 0, builtins = 0, switches = 0;
    for (const auto* node : parsed.nodes()) {
      if (const auto* fn = cursiv::ast_cast<ast::FnProto>(node))
        functions += fn->params.size() == 2;
      if (const auto* call = cursiv::ast_cast<ast::CallExpr>(node))
        calls += call->args.size() == 2;
      if (const auto* call = cursiv::ast_cast<ast::BuiltinCall>(node))
        builtins += call->args.size() == 2;
      if (const auto* sw = cursiv::ast_cast<ast::SwitchExpr>(node))
        switches += sw->prongs.size() == 2;
    }
    CHECK(functions == 1 && calls == 1);
    const auto nested =
        std::string_view(source).find("@as") != std::string_view::npos;
    CHECK(builtins == nested && switches == nested);
  }
  // Exact literals freshly accepted by Zig0.17 fmt and ast-check.
  for (const auto source :
       {R"Z(const x='😀';)Z", R"Z(const x='\xff';)Z",
        R"Z(const x='\u{d800}';)Z", R"Z(const x="\x00\u{1f600}";)Z",
        R"Z(const @"\u{61}"=1;)Z", R"Z(const @"return"=1;)Z",
        "const returnValue=1;", "const x=0x1.2;"}) {
    cursiv::test::expectCleanParse(parser, source, source);
  }
  for (const auto source :
       {R"Z(const x='ab';)Z", R"Z(const x='';)Z", R"Z(const x='\q';)Z",
        R"Z(const x='\x1';)Z", R"Z(const x='\u{110000}';)Z",
        R"Z(const x="\q";)Z", R"Z(const x="\x1";)Z", R"Z(const x="\u{d800}";)Z",
        R"Z(const x="\u{110000}";)Z", R"Z(const @""=1;)Z",
        R"Z(const @"\x00"=1;)Z", R"Z(const @"\q"=1;)Z", "const x=\"a\tb\";",
        "const x='\xff';", "extern fn f(noalias ...) void;",
        "extern fn f(comptime ...) void;", "extern fn f(,) void;",
        "const x = f(,);", "const x = @as(u8,,1);",
        "const x = switch(v) { else => 1,, };"}) {
    const auto r = parser.parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  const auto variadic = cursiv::test::expectCleanParse(
      parser, "extern fn f(\n /// rest arguments\n ...\n) void;");
  bool documented = false;
  for (const auto* node : variadic.nodes()) {
    if (const auto* param = cursiv::ast_cast<ast::ParamDecl>(node))
      documented |=
          param->variadic && param->docComment &&
          param->docComment->find("rest arguments") != std::string_view::npos;
  }

  REQUIRE(documented);
  const auto r = parser.parse(
      R"Z(const @"return"="\x00\u{1f600}"; const c='😀';)Z", cursiv::kNoCancel);
  bool name = false, string = false, character = false;
  for (const auto* node : r.nodes()) {
    if (const auto* n = cursiv::ast_cast<ast::VarDeclProto>(node))
      name |= n->name == R"Z(@"return")Z";
    if (const auto* n = cursiv::ast_cast<ast::StringLiteral>(node))
      string |= n->text == R"Z("\x00\u{1f600}")Z";
    if (const auto* n = cursiv::ast_cast<ast::CharLiteral>(node))
      character |= n->text == "'😀'";
  }
  REQUIRE(name);
  REQUIRE(string);
  REQUIRE(character);
  auto validate = [&](std::string source, std::string_view code,
                      unsigned expected) {
    cursiv::Document d(cursiv::TextDocument::create(
        "file:///native-followup.zig", "zig", 0, std::move(source)));
    d.language = &services;
    d.parseResult = parser.parse(d.textDocument().getText(), cursiv::kNoCancel);
    REQUIRE(d.parseResult.accepted);
    REQUIRE(!d.parseRecovered());
    CHECK(d.parseResult.diagnostics.empty());
    if (d.parseResult.value) d.parseResult.value->parent = &d;
    const auto diagnostics =
        services.documentValidator->validateDocument(d, cursiv::kNoCancel);
    unsigned count = 0;
    for (const auto& d : diagnostics)
      if (d.code && d.code->isString() && d.code->string() == code) ++count;
    CHECK(count == expected);
  };
  validate(R"Z(const T=struct { a:u8, @"a":u8, };)Z", "zig.duplicate-field", 2);
  validate(R"Z(const T=struct { a:u8, @"\u{61}":u8, };)Z",
           "zig.duplicate-field", 2);
  validate("const x=0x1pA;", "zig.number", 1);
  validate("const x=0x1.2;", "zig.number", 0);
  validate("const T=[]align(4) align(8) u8;", "zig.type-modifier", 1);
  validate("const T=*addrspace(.generic) addrspace(.generic) u8;",
           "zig.type-modifier", 1);
  validate("const T=*const const u8;", "zig.type-modifier", 1);
  validate("const T=*volatile volatile u8;", "zig.type-modifier", 1);
  validate("const T=[*]allowzero allowzero u8;", "zig.type-modifier", 1);
  validate("const T=*const volatile allowzero u8;", "zig.type-modifier", 0);
}
}  // namespace zig_native_followup
