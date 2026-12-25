#pragma once

#include <string>
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "javascript/ast.hpp"

namespace javascript_native_followup {
template <class Language>
void run(const Language& language) {
  namespace a = javascript::ast;

  constexpr std::string_view source =
      R"js(const \u{10400}=1; const a\u0301=2; object.\u0069f;
class C { #x; static {} async
f(o) { return #x in o + 1; } }
let x=1; x-->0; const n=08; const m=09.5;
)js";
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* root = result.template valueAs<a::Program>();
  CHECK(root);
  bool astral = false, combining = false, property = false, staticBlock = false;
  bool asyncField = false, method = false, brand = false, postfix = false,
       leadingZero = false;
  unsigned members = 0;
  for (const auto* node : result.nodes()) {
    if (const auto* p = cursiv::ast_cast<a::Ident>(node)) {
      astral |= p->name == "𐐀";
      combining |= p->name == "á";
      property |= p->name == "if" && cursiv::ast_cast<a::MemberExpr>(p->parent);
    }
    if (const auto* p = cursiv::ast_cast<a::ClassMember>(node)) {
      ++members;
      staticBlock |= p->staticBlock && p->isStatic;
      const auto* key = cursiv::ast_cast<a::Ident>(p->key);
      asyncField |= key && key->name == "async" && !p->isAsync && !p->isMethod;
      method |= key && key->name == "f" && p->isMethod && !p->isAsync;
    }
    if (const auto* p = cursiv::ast_cast<a::BinaryExpr>(node)) {
      const auto* left = cursiv::ast_cast<a::Ident>(p->left);
      const auto* right = cursiv::ast_cast<a::BinaryExpr>(p->right);
      brand |= p->op == "in" && left && left->name == "#x" && right &&
               right->op == "+";
      const auto* update = cursiv::ast_cast<a::PostfixUpdateExpr>(p->left);
      postfix |= p->op == ">" && update && update->op == "--";
    }
    if (const auto* p = cursiv::ast_cast<a::NumberLit>(node))
      leadingZero |= p->text == "09.5";
  }
  CHECK(astral);
  CHECK(combining);
  CHECK(property);
  CHECK(staticBlock);
  CHECK(asyncField);
  CHECK(method);
  CHECK(brand);
  CHECK(postfix);
  CHECK(leadingZero);
  CHECK(members == 4);
  if (root) {
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) -> void {
      const bool first = seen.insert(&node).second;
      CHECK(first);
      if (!first) return;
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == &node);
            CHECK(result.cst().contains(node.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    walk(walk, *root);
    CHECK(seen.size() == result.nodes().size());
  }
  const std::string physical = "const t=`a\r\nb`;";
  const auto templateResult =
      cursiv::test::expectCleanParse(*language.language.parser, physical);
  bool normalized = false;
  for (const auto* node : templateResult.nodes())
    if (const auto* p = cursiv::ast_cast<a::TemplateLit>(node))
      normalized |= p->quasis.size() == 1 && p->quasis[0] == "a\nb";
  CHECK(normalized);
  for (const auto source :
       {"export default function() {}", "export default async function() {}",
        "export default class {}"}) {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  source, source);
    const auto* p = r.template valueAs<a::Program>();
    const auto* e = p && p->body.size() == 1
                        ? cursiv::ast_cast<a::ExportStmt>(p->body[0])
                        : nullptr;
    bool anonymous = false;
    if (e && e->declaration) {
      if (const auto* f = cursiv::ast_cast<a::FunctionDecl>(e->declaration))
        anonymous = f->name.empty();
      if (const auto* c = cursiv::ast_cast<a::ClassDecl>(e->declaration))
        anonymous = c->name.empty();
    }
    CHECK(e && e->isDefault);
    CHECK(anonymous);
    CHECK(e && !e->defaultExpr);
  }
  const auto asyncResult = cursiv::test::expectCleanParse(
      *language.language.parser, "async\nfunction f() {}");
  const auto* asyncProgram = asyncResult.template valueAs<a::Program>();
  const auto* f = asyncProgram && asyncProgram->body.size() == 2
                      ? cursiv::ast_cast<a::FunctionDecl>(asyncProgram->body[1])
                      : nullptr;
  CHECK(f && !f->isAsync);
  for (const auto source :
       {"async/*\n*/function f(){}", "async\u2028function f(){}"}) {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  source, source);
    const auto* p = r.template valueAs<a::Program>();
    const auto* function = p && p->body.size() == 2
                               ? cursiv::ast_cast<a::FunctionDecl>(p->body[1])
                               : nullptr;
    CHECK(function && !function->isAsync);
  }
  const auto restricted = cursiv::test::expectCleanParse(
      *language.language.parser, "async/**/function f(){}");
  const auto* restrictedProgram = restricted.template valueAs<a::Program>();
  const auto* restrictedFunction =
      restrictedProgram && restrictedProgram->body.size() == 1
          ? cursiv::ast_cast<a::FunctionDecl>(restrictedProgram->body[0])
          : nullptr;
  CHECK(restrictedFunction && restrictedFunction->isAsync);
  const auto arrowResult = cursiv::test::expectCleanParse(
      *language.language.parser, "const fn=async\nx=>x;");
  const auto* arrowProgram = arrowResult.template valueAs<a::Program>();
  bool arrow = false;
  for (const auto* n : arrowResult.nodes())
    if (const auto* p = cursiv::ast_cast<a::ArrowFunctionExpr>(n))
      arrow |= !p->isAsync;
  CHECK(arrowProgram && arrowProgram->body.size() == 2);
  CHECK(arrow);
  // A `(`, a `[` or a template goes on with the chain of the line before; after
  // a postfix operator it opens a statement.
  const auto chainResult = cursiv::test::expectCleanParse(
      *language.language.parser,
      "a\n(b)\n[c]\n`d`;\na++\n(b);\na--\n`d`;\na?.b\n(c);\n"
      "new a.b[c](d).e;\nlabel: async\n(x);\nexport default async(x);");
  const auto* chains = chainResult.template valueAs<a::Program>();
  CHECK(chains && chains->body.size() == 9);
  if (chains && chains->body.size() == 9) {
    const auto expression = [&](std::size_t i) -> const a::Expr* {
      const auto* s = cursiv::ast_cast<a::ExprStmt>(chains->body[i]);
      return s ? s->expression : nullptr;
    };
    const auto* tagged = cursiv::ast_cast<a::TemplateLit>(expression(0));
    const auto* element =
        tagged ? cursiv::ast_cast<a::MemberExpr>(tagged->tag) : nullptr;
    CHECK(element && element->computed &&
          cursiv::ast_cast<a::CallExpr>(element->object));
    CHECK(cursiv::ast_cast<a::PostfixUpdateExpr>(expression(1)));
    CHECK(cursiv::ast_cast<a::Ident>(expression(2)));
    CHECK(cursiv::ast_cast<a::PostfixUpdateExpr>(expression(3)));
    const auto* text = cursiv::ast_cast<a::TemplateLit>(expression(4));
    CHECK(text && !text->tag);
    const auto* call = cursiv::ast_cast<a::CallExpr>(expression(5));
    const auto* callee =
        call ? cursiv::ast_cast<a::MemberExpr>(call->callee) : nullptr;
    CHECK(callee && callee->optional);
    const auto* member = cursiv::ast_cast<a::MemberExpr>(expression(6));
    const auto* created =
        member ? cursiv::ast_cast<a::NewExpr>(member->object) : nullptr;
    CHECK(created && created->args.size() == 1 &&
          cursiv::ast_cast<a::MemberExpr>(created->callee));
    const auto* label = cursiv::ast_cast<a::LabeledStmt>(chains->body[7]);
    const auto* labeled =
        label ? cursiv::ast_cast<a::ExprStmt>(label->body) : nullptr;
    CHECK(labeled && cursiv::ast_cast<a::CallExpr>(labeled->expression));
    const auto* exported = cursiv::ast_cast<a::ExportStmt>(chains->body[8]);
    CHECK(exported && cursiv::ast_cast<a::CallExpr>(exported->defaultExpr));
  }
  for (const auto source :
       {"#!/usr/bin/env node\nconst x=1;", "--> initial\nconst x=1;",
        "const x=1;\n --> line\nconst y=2;", "class C { a\nb }",
        "import * as local from 'm';", "tag`\\8`;",
        "class C { static constructor() {} static get constructor() {} }",
        "const x = (a?.b)`c`;", "const x = a[b?.c]`d`;", "const x = tag`x`?.b;",
        "const x = a?.b;\n`c`;", "new A()?.b();", "new (a?.b)();",
        "new a[b?.c]();", "new (a?.b).C;",
        R"js(import data from "m" with {type:"json", "😀":"yes"};)js",
        "class C { get #x(){return 1;} set #x(v){} }",
        "class C { static { async function f(){await x; return 1;} } }"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
    const auto v = cursiv::test::validationHelper(language.language, source);
    CHECK(v.diagnostics.empty());
  }
  struct Invalid {
    const char* source;
    const char* code;
  };
  for (
      const auto& c :
      {Invalid{R"js(var \u0069f=1;)js", "javascript.reserved-name"},
       Invalid{"'use strict'; var yield=1;", "javascript.reserved-name"},
       Invalid{R"js(const s="\xGG";)js", "javascript.escape"},
       Invalid{R"js(const s="\u{110000}";)js", "javascript.escape"},
       Invalid{R"js('use strict'; const s="\1";)js",
               "javascript.strict-escape"},
       Invalid{"`\\8`;", "javascript.template-escape"},
       Invalid{"/a/gg;", "javascript.regex-flags"},
       Invalid{"/a/uv;", "javascript.regex-flags"},
       Invalid{"function f(...x=[]) {}", "javascript.rest-parameter"},
       Invalid{"({get x(a){}});", "javascript.accessor-parameters"},
       Invalid{"({set x(){}});", "javascript.accessor-parameters"},
       Invalid{"function f(a=1){'use strict';}",
               "javascript.strict-parameters"},
       Invalid{"'use strict'; with(x) {}", "javascript.strict-with"},
       Invalid{"new.target;", "javascript.new-target"},
       Invalid{"class C { async constructor() {} }", "javascript.constructor"},
       Invalid{"class C { constructor; }", "javascript.constructor"},
       Invalid{"class C { static prototype() {} }",
               "javascript.static-prototype"},
       Invalid{"class C { #x; #x; }", "javascript.duplicate-private-name"},
       Invalid{"const C = class { static get #x(){return 1;} set #x(v){} };",
               "javascript.duplicate-private-name"},
       Invalid{"class C { static { await x; } }", "javascript.static-block"},
       Invalid{"class C { static { return; } }", "javascript.static-block"},
       Invalid{
           R"js(import data from "m" with {type:"json", "t\u0079pe":"css"};)js",
           "javascript.duplicate-import-attribute"},
       Invalid{R"js(export * from "m" with {"😀":"a", "\uD83D\uDE00":"b"};)js",
               "javascript.duplicate-import-attribute"},
       Invalid{R"js(import "m" with {type:"\xGG"};)js",
               "javascript.import-attribute-escape"},
       Invalid{"import {'x'} from 'm';", "javascript.import-binding"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, c.source,
                                   c.source);
    const auto v = cursiv::test::validationHelper(language.language, c.source);
    bool code = false;
    for (const auto& d : v.diagnostics) code |= d.code == c.code;
    CHECK(code);
  }
  for (const auto bad : {"class C { a b }",
                         "function f(...x,y) {}",
                         "function f(...x,) {}",
                         "(...x,)=>x;",
                         "\n#!x\nlet a=1;",
                         "\xEF\xBB\xBF#!x\nlet a=1;",
                         "<![CDATA[x]]>",
                         R"js(var \u0030a=1;)js",
                         R"js(var \u0020=1;)js",
                         R"js(var \u{110000}=1;)js",
                         "function f(){new.foo;}",
                         "import.foo;",
                         R"js(function f(){new.\u0074arget;})js",
                         R"js(import.\u006deta;)js",
                         "const r=/a\u2028b/;",
                         "const r=/[a\u2029]/;",
                         "const x = a?.b`c`;",
                         "const x = a?.b.c(d)`e${f}`;",
                         "const x = a?.[b]?.()\n`c`;",
                         "new a?.b();",
                         "new a?.();",
                         "new a?.[b];",
                         "new a.b\n?.c;",
                         "new a.b?.c;",
                         "new a.b?.();",
                         "new a.b?.[c];",
                         "a++(b);",
                         "a++.b;",
                         "a++--;",
                         "a?.b++;",
                         "a\n(b)=>c;",
                         "async\n(a)=>1;",
                         "async function(){}",
                         "async function f(){}.b;",
                         "async function f(){}();",
                         "export default async function(){}();",
                         "export default async function f(){}.b;"}) {
    const auto r = language.language.parser->parse(bad, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
}
}  // namespace javascript_native_followup
