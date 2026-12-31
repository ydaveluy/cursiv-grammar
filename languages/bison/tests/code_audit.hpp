#pragma once

#include <functional>
#include <string>
#include <unordered_set>

#include "bison/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"

namespace code_audit {
template <class T>
const T* find(const cursiv::ParseResult& result) {
  for (const auto* n : result.nodes())
    if (const auto* t = cursiv::ast_cast<T>(n)) return t;
  return nullptr;
}
template <class Language>
void run(const Language& language) {
  namespace ast = bison::ast;

  auto parse = [&](std::string_view text) {
    auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    std::unordered_set<const cursiv::AstNode*> reached;
    std::function<void(const cursiv::AstNode*, const cursiv::AstNode*)> walk =
        [&](const auto* n, const auto* parent) {
          if (!n) return;
          CHECK(n->parent == parent);
          if (!reached.insert(n).second) {
            CHECK(!"unique ownership");
            return;
          }
          language.language.astReflection->visitProperties(
              *n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
                walk(&child, n);
              });
        };
    walk(result.value, nullptr);
    CHECK(reached.size() == result.nodes().size());
    return result;
  };
  {
    constexpr auto source = R"(%header "p.h"
%term <std::vector<std::pair<int, long>>> X 0x100 _("number")
%lex-param { int x } { void* y }
%start .start tail
%%
.start[ /* lhs */ root ]: X[ // item
 value ] <std::vector<int>>{ use($value); }[ /* action */ out ] %? 
{ 1 };;| %empty;;
tail: 'a'
%%
 	/* keep */
)";
    const auto r = parse(source);
    const auto* f = r.template valueAs<ast::File>();
    CHECK(f && f->prologue.size() == 4 && f->grammarSection.size() == 2);
    const auto* token = find<ast::TokenSymbol>(r);
    const auto* group = find<ast::TokenGroup>(r);
    CHECK(token && group && token->name == "X" && token->number == "0x100" &&
          token->alias == "\"number\"" &&
          group->tag == "<std::vector<std::pair<int, long>>>");
    if (f && f->prologue.size() == 4) {
      const auto* params = std::get<ast::Directive*>(f->prologue[2]);
      const auto* start = std::get<ast::Directive*>(f->prologue[3]);
      CHECK(params->actions.size() == 2 &&
            params->actions[0]->code == " int x " &&
            params->actions[1]->code == " void* y ");
      CHECK(start->symbols.size() == 2 &&
            start->symbols[0]->symbol.refText == ".start" &&
            start->symbols[1]->symbol.refText == "tail");
    }
    const auto* production = find<ast::Production>(r);
    const auto* pred = find<ast::Predicate>(r);
    CHECK(production && production->name == ".start" &&
          production->namedRef == "root" &&
          production->alternatives.size() == 2);
    CHECK(pred && pred->code == " 1 ");
    bool action = false, symbol = false;
    for (const auto* n : r.nodes()) {
      if (const auto* s = cursiv::ast_cast<ast::SymbolRef>(n))
        symbol |= s->symbol.refText == "X" && s->namedRef == "value";
      if (const auto* a = cursiv::ast_cast<ast::Action>(n))
        action |= a->tag == "<std::vector<int>>" && a->namedRef == "out" &&
                  a->code == " use($value); ";
    }
    CHECK(action && symbol);
    CHECK(f && f->epilogue == "\n \t/* keep */\n");
  }
  {
    const auto r = parse(
        "%define api.value.type {std::vector<int>}\n%define api.prefix "
        "\"foo\"\n%define parse.trace\n%%\ns: %empty");
    const auto* f = r.template valueAs<ast::File>();
    if (f && f->prologue.size() == 3) {
      const auto* a = std::get<ast::Directive*>(f->prologue[0]);
      const auto* b = std::get<ast::Directive*>(f->prologue[1]);
      const auto* c = std::get<ast::Directive*>(f->prologue[2]);
      CHECK(a->args.size() == 2 && a->args[1] == "{std::vector<int>}" &&
            b->args.size() == 2 && b->args[1] == "\"foo\"" &&
            c->args.size() == 1);
    } else
      CHECK(!"three define declarations");
    CHECK(f && !f->epilogue);
  }
  {
    const auto r = parse("%%\ns: %empty\n%%");
    const auto* f = r.template valueAs<ast::File>();
    CHECK(f && f->epilogue && f->epilogue->empty());
  }
  {
    const auto r = parse("%%\ns: 'a'\n%token X;\nt: X");
    const auto* f = r.template valueAs<ast::File>();
    CHECK(f && f->grammarSection.size() == 3 &&
          std::holds_alternative<ast::SymbolDecl*>(f->grammarSection[1]));
  }
  {
    // Without a `;`, a name before a `:` opens the next production; after a
    // token, a string is its alias.
    const auto r = parse(
        "%token A \"x\" 'b' 3 \"y\" C\n%%\ns[r]: A[a] \"x\" t /* k */ : C | t\n"
        "u[v] // l\n: 'b' {} t: s[n]");
    const auto* f = r.template valueAs<ast::File>();
    REQUIRE(f && f->prologue.size() == 1 && f->grammarSection.size() == 4);
    const auto* tokens = std::get<ast::SymbolDecl*>(f->prologue[0]);
    REQUIRE(tokens->groups.size() == 1 &&
            tokens->groups[0]->symbols.size() == 3);
    CHECK(tokens->groups[0]->symbols[0]->alias == "\"x\"" &&
          tokens->groups[0]->symbols[1]->number == "3" &&
          tokens->groups[0]->symbols[1]->alias == "\"y\"" &&
          tokens->groups[0]->symbols[2]->name == "C");
    std::string heads;
    for (const auto& item : f->grammarSection) {
      const auto* p = std::get<ast::Production*>(item);
      heads += std::string(p->name) + "[" + std::string(p->namedRef) + "]";
      for (const auto* a : p->alternatives)
        heads += std::to_string(a->elements.size());
      heads += " ";
    }
    CHECK(heads == "s[r]2 t[]11 u[v]2 t[]1 ");
    for (const char* source :
         {"%token \"x\"\n%%\ns: A;", "%token A \"x\" \"y\"\n%%\ns: A;",
          "%token A <t> \"x\"\n%%\ns: A;"}) {
      const auto refused =
          language.language.parser->parse(source, cursiv::kNoCancel);
      CHECK(!refused.diagnostics.empty());
    }
  }
  for (auto body :
       {std::string_view(" // continued\\\n } inside comment\n f(); "),
        std::string_view(" /\\\n* } *\\\n/ f(); "),
        std::string_view(" <% int a; %> "),
        std::string_view(" <\\\n% int a; %\\\n> "),
        std::string_view(" value <<% x; ")}) {
    const std::string text = "%%\ns: 'a' {" + std::string(body) + "}\nt: 'b'";
    const auto r = parse(text);
    const auto* action = find<ast::Action>(r);
    const auto* f = r.template valueAs<ast::File>();
    CHECK(action && action->code == body && f && f->grammarSection.size() == 2);
  }
  {
    const auto r = parse(
        "#line 12 \"x.y\"\n%token X,Y\v\n%%\n.s: '\\x2b' '\\u0041' "
        "'\\U00000042' '\\177' X,Y");
    const auto* p = find<ast::Production>(r);
    CHECK(p && p->name == ".s" && p->alternatives.size() == 1 &&
          p->alternatives[0]->elements.size() == 6);
  }
  {
    const std::string source =
        R"(%token BAD 0x80000000 ESC "\q" NONBYTE '\400' λ MAX 2147483647
%nterm 'z'
%%
s: %empty BAD %dprec 0 %prec BAD %prec BAD;
t: %empty {} {};
)";
    cursiv::Document doc(
        cursiv::TextDocument::create("memory:bison", "bison", 0, source));
    doc.parseResult = parse(source);
    unsigned errors = 0;
    auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
    cursiv::ValidationAcceptor accept(sink, doc, source);
    for (const auto* n : doc.parseResult.nodes()) {
      if (const auto* x = cursiv::ast_cast<ast::Production>(n))
        language.language.validator->checkProduction(*x, accept);
      if (const auto* x = cursiv::ast_cast<ast::SymbolRef>(n))
        language.language.validator->checkSymbol(*x, accept);
      if (const auto* x = cursiv::ast_cast<ast::TokenSymbol>(n))
        language.language.validator->checkToken(*x, accept);
      if (const auto* x = cursiv::ast_cast<ast::SymbolDecl>(n))
        language.language.validator->checkDeclaration(*x, accept);
      if (const auto* x = cursiv::ast_cast<ast::Alternative>(n))
        language.language.validator->checkAlternative(*x, accept);
      if (const auto* x = cursiv::ast_cast<ast::RhsMisc>(n))
        language.language.validator->checkMisc(*x, accept);
      if (const auto* x = cursiv::ast_cast<ast::Directive>(n))
        language.language.validator->checkDirective(*x, accept);
    }
    CHECK(errors == 10);
  }
  for (auto source :
       {std::string_view("%{'a';%}\n%%\ns: 'a';"),
        std::string_view("%destructor {} '\\q'\n%%\ns: 'a' {}[λ];")}) {
    cursiv::Document doc(cursiv::TextDocument::create(
        "memory:bison-code", "bison", 0, std::string(source)));
    doc.parseResult = parse(source);
    unsigned errors = 0;
    auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
    cursiv::ValidationAcceptor accept(sink, doc, source);
    for (const auto* n : doc.parseResult.nodes()) {
      if (const auto* x = cursiv::ast_cast<ast::Directive>(n))
        language.language.validator->checkDirective(*x, accept);
      if (const auto* x = cursiv::ast_cast<ast::Action>(n))
        language.language.validator->checkAction(*x, accept);
      if (const auto* x = cursiv::ast_cast<ast::SymbolRef>(n))
        language.language.validator->checkSymbol(*x, accept);
    }
    CHECK(errors == (source.starts_with("%{") ? 0 : 2));
  }
}
}  // namespace code_audit
