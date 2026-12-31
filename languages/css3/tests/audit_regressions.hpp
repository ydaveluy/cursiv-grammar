#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <variant>

#include "css3/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"

namespace css3_audit {

// The declarations, rules and at-rules of `node`: `a=2;` is a property with two
// values.
inline std::string outline(const cursiv::AstNode* node) {
  using namespace css3::ast;
  std::string out;
  const auto add = [&](const auto* child) { out += outline(child); };
  if (const auto* sheet = cursiv::ast_cast<Stylesheet>(node)) {
    for (const auto* statement : sheet->statements) add(statement);
    return out;
  }
  if (const auto* declaration = cursiv::ast_cast<Declaration>(node))
    return std::string(declaration->property) + "=" +
           std::to_string(declaration->value.size()) + ";";
  if (const auto* rule = cursiv::ast_cast<Ruleset>(node)) {
    for (const auto* declaration : rule->declarations) add(declaration);
    for (const auto* statement : rule->statements) add(statement);
    return "rule{" + out + "}";
  }
  if (const auto* at = cursiv::ast_cast<UnknownAtRule>(node)) {
    if (!at->body) return std::string(at->name) + ";";
    for (const auto& item : at->body->items) std::visit(add, item);
    return std::string(at->name) + "{" + out + "}";
  }
  return "value;";
}

inline void run(const cursiv::Parser& parser) {
  using namespace css3::ast;

  const auto parse = [&](std::string_view text) {
    auto result = cursiv::test::expectCleanParse(parser, text);

    return result;
  };
  for (const auto& [source, expected] :
       {std::pair<std::string_view, std::string_view>{
            R"(.x { content: "\41 \1f600 "; })", "A😀"},
        {".x { content: \"a\\\r\nb\"; }", "ab"},
        {R"(.x { content: "\0 \d800 \110000 "; })", "���"}}) {
    const auto result = parse(source);
    unsigned strings = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* string = cursiv::ast_cast<StringLit>(node)) {
        ++strings;
        CHECK(string->value == expected);
      }
    }
    CHECK(strings == 1);
  }
  {
    const auto result = parse(".--x { --:; --1:var(--x, blue); y:var(--x,); }");
    unsigned declarations = 0, variables = 0, classes = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* declaration = cursiv::ast_cast<Declaration>(node)) {
        ++declarations;
        if (declaration->property == "--") CHECK(declaration->value.empty());
      }
      if (const auto* var = cursiv::ast_cast<VarRef>(node)) {
        ++variables;
        CHECK(var->name == "--x" && var->hasFallback);
        const auto* parent = cursiv::ast_cast<Declaration>(var->parent);
        CHECK(parent != nullptr);
        if (parent)
          CHECK(var->fallback.size() == (parent->property == "y" ? 0 : 1));
      }
      if (const auto* cls = cursiv::ast_cast<ClassSelector>(node)) {
        ++classes;
        CHECK(cls->name == "--x");
      }
    }
    CHECK(declarations == 3 && variables == 2 && classes == 1);
  }
  {
    const auto result = parse("a[data-x=\"A\" i] { color:red; }");
    unsigned attributes = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* attribute = cursiv::ast_cast<AttribSelector>(node)) {
        ++attributes;
        CHECK(attribute->name == "data-x" && attribute->value == "A" &&
              attribute->modifier == "i");
      }
    }
    CHECK(attributes == 1);
  }
  for (const auto* source :
       {"a[x=y I]{}", "a[x='y' s]{}", R"(a[x="y" \69 ]{})",
        R"(a[x=y \000053]{})"})
    parse(source);
  for (const auto* source :
       {"a[x=y junk]{}", "a[x='y' ii]{}", "a[x='y' i s]{}",
        R"(a[x=y \69 s]{})"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const std::string_view source :
       {":is(.a,.b) { color:red; }", ":not(.a > .b) { color:red; }"}) {
    const auto result = parse(source);
    unsigned pseudos = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* pseudo = cursiv::ast_cast<PseudoSelector>(node)) {
        ++pseudos;
        CHECK(pseudo->args.size() == 5);
      }
    }
    CHECK(pseudos == 1);
  }
  {
    const auto result = parse("a { --x:; color:; }");
    unsigned declarations = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* declaration = cursiv::ast_cast<Declaration>(node)) {
        ++declarations;
        CHECK(declaration->value.empty());
      }
    }
    CHECK(declarations == 2);
  }
  {
    const auto result = parse("a { x:var(--x, var(--y, red)); }");
    unsigned variables = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* var = cursiv::ast_cast<VarRef>(node)) {
        ++variables;
        CHECK(var->hasFallback && var->fallback.size() == 1);
        if (var->name == "--x" && !var->fallback.empty())
          CHECK(cursiv::ast_cast<VarRef>(var->fallback[0]) != nullptr);
      }
    }
    CHECK(variables == 2);
  }

  {
    const auto result = parse(R"css(.a/* x y */.b, .a /* comment */ .b {
      empty:url(); escaped:url(a\20 b); spaced:url (x);
      signed:- 1px; tight:-1px; block:{foo:1; nested:{bar:2;}};
      fn:calc (1 + 2); variable:var (--x);
      actual:calc(1px /* x */ + /* y */ 2px);
      comments:calc(1px/* x */+/* y */2px);
    })css");
    const auto* sheet = result.valueAs<Stylesheet>();
    const auto* rule = sheet && sheet->statements.size() == 1
                           ? cursiv::ast_cast<Ruleset>(sheet->statements[0])
                           : nullptr;
    CHECK(rule && rule->selectors && rule->selectors->selectors.size() == 2 &&
          rule->declarations.size() == 10);
    if (rule && rule->selectors && rule->selectors->selectors.size() == 2) {
      const auto* compound = rule->selectors->selectors[0];
      const auto* descendant = rule->selectors->selectors[1];
      CHECK(compound->sequences.size() == 1 &&
            compound->sequences[0]->items.size() == 2);
      CHECK(descendant->sequences.size() == 2 &&
            descendant->sequences[1]->combinator == Combinator::descendant);
    }
    if (rule && rule->declarations.size() == 10) {
      const auto* empty =
          rule->declarations[0]->value.size() == 1
              ? cursiv::ast_cast<UrlRef>(rule->declarations[0]->value[0])
              : nullptr;
      const auto* url =
          rule->declarations[1]->value.size() == 1
              ? cursiv::ast_cast<UrlRef>(rule->declarations[1]->value[0])
              : nullptr;
      CHECK(empty && empty->value.empty() && url && url->value == "a b");
      for (const unsigned i : {2u, 6u, 7u}) {
        const auto* declaration = rule->declarations[i];
        CHECK(declaration->value.size() == 2 &&
              cursiv::ast_cast<IdentValue>(declaration->value[0]) &&
              cursiv::ast_cast<GroupValue>(declaration->value[1]));
      }
      const auto* signed_value = rule->declarations[3];
      CHECK(signed_value->value.size() == 2 &&
            cursiv::ast_cast<PunctValue>(signed_value->value[0]) &&
            cursiv::ast_cast<DimensionLit>(signed_value->value[1]));
      const auto* tight =
          rule->declarations[4]->value.size() == 1
              ? cursiv::ast_cast<DimensionLit>(rule->declarations[4]->value[0])
              : nullptr;
      CHECK(tight && tight->negative && tight->text == "1px");
      const auto* raw =
          rule->declarations[5]->value.size() == 1
              ? cursiv::ast_cast<RawBlock>(rule->declarations[5]->value[0])
              : nullptr;
      CHECK(raw && raw->items.size() == 2);
      CHECK(rule->declarations[8]->value.size() == 1 &&
            cursiv::ast_cast<CalcExpr>(rule->declarations[8]->value[0]));
      CHECK(rule->declarations[9]->value.size() == 1 &&
            cursiv::ast_cast<FunctionCall>(rule->declarations[9]->value[0]));
    }
  }
  {
    const auto result = parse(R"css(@page Chapter:left:first, :right {
      size:A4;
      @top-center {content:"Title";}
    })css");
    const auto* sheet = result.valueAs<Stylesheet>();
    const auto* page = sheet && sheet->statements.size() == 1
                           ? cursiv::ast_cast<AtPage>(sheet->statements[0])
                           : nullptr;
    CHECK(page && page->selectors.size() == 2 &&
          page->declarations.size() == 1 && page->margins.size() == 1);
    if (page && page->selectors.size() == 2 && page->margins.size() == 1) {
      CHECK(page->selectors[0]->name == "Chapter" &&
            page->selectors[0]->pseudos.size() == 2 &&
            page->selectors[0]->pseudos[0] == "left" &&
            page->selectors[0]->pseudos[1] == "first");
      CHECK(page->selectors[1]->name.empty() &&
            page->selectors[1]->pseudos.size() == 1 &&
            page->selectors[1]->pseudos[0] == "right");
      CHECK(page->margins[0]->name == "@top-center" &&
            page->margins[0]->declarations.size() == 1);
    }
  }
  for (const std::string_view source :
       {"@supports future(foo) {}", "@supports not(display:block) {}"}) {
    const auto result = parse(source);
    const auto* sheet = result.valueAs<Stylesheet>();
    const auto* supports =
        sheet && sheet->statements.size() == 1
            ? cursiv::ast_cast<AtSupports>(sheet->statements[0])
            : nullptr;
    const auto* general =
        supports ? cursiv::ast_cast<SupportsGeneral>(supports->condition)
                 : nullptr;
    CHECK(general && general->items.size() == 1 &&
          cursiv::ast_cast<FunctionCall>(general->items[0]));
  }
  {
    const auto result = parse("@mediaé(foo);");
    const auto* sheet = result.valueAs<Stylesheet>();
    const auto* unknown =
        sheet && sheet->statements.size() == 1
            ? cursiv::ast_cast<UnknownAtRule>(sheet->statements[0])
            : nullptr;
    CHECK(unknown && unknown->name == "@mediaé");
  }
  {
    const auto result = parse(
        R"css(@keyframes "slide" {from {opacity:0;} to {opacity:1;}})css");
    const auto* sheet = result.valueAs<Stylesheet>();
    const auto* frames =
        sheet && sheet->statements.size() == 1
            ? cursiv::ast_cast<AtKeyframes>(sheet->statements[0])
            : nullptr;
    CHECK(frames && frames->name == "slide" && frames->blocks.size() == 2);
  }
  {
    const auto result = parse("a {x:U+12??; y:U+?F; z:U+1?-AF;}");
    unsigned ranges = 0, tails = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* range = cursiv::ast_cast<UnicodeRangeLit>(node)) {
        CHECK(range->text == "U+12??" || range->text == "U+?" ||
              range->text == "U+1?");
        ++ranges;
      }
      if (const auto* tail = cursiv::ast_cast<IdentValue>(node))
        if (tail->name == "F" || tail->name == "-AF") ++tails;
    }
    CHECK(ranges == 3 && tails == 2);
  }
  {
    const auto result = parse(R"css(@layer base {
      a:hover, &.b {c:d}
      i:not([j^="k"]) {}
      e: f g;
      h:{c:d};
      --l:m {c:d} n
    } @layer x; o:p {q:-1px +2x - 3 rgba (4) url(var) calc(5)})css");
    const auto* sheet = result.valueAs<Stylesheet>();
    REQUIRE(sheet && sheet->statements.size() == 3);
    const auto* base = cursiv::ast_cast<UnknownAtRule>(sheet->statements[0]);
    const auto* bare = cursiv::ast_cast<UnknownAtRule>(sheet->statements[1]);
    const auto* rule = cursiv::ast_cast<Ruleset>(sheet->statements[2]);
    REQUIRE(base && base->body && base->prelude.size() == 1);
    CHECK(bare && !bare->body && bare->prelude.size() == 1);
    CHECK(outline(base) == "@layer{rule{c=1;}rule{}e=2;h=1;--l=3;}");
    const auto* first = std::get<Statement*>(base->body->items[0]);
    const auto& selectors =
        cursiv::ast_cast<Ruleset>(first)->selectors->selectors;
    REQUIRE(selectors.size() == 2);
    const auto& nested = selectors[1]->sequences[0]->items;
    CHECK(nested.size() == 2 &&
          std::holds_alternative<NestingSelector*>(nested[0]));
    REQUIRE(rule && rule->declarations.size() == 1 &&
            rule->declarations[0]->value.size() == 8);
    const auto& values = rule->declarations[0]->value;
    const auto* known = cursiv::ast_cast<DimensionLit>(values[0]);
    const auto* unknown = cursiv::ast_cast<UnknownDimensionLit>(values[1]);
    CHECK(known && known->negative && known->text == "1px");
    CHECK(unknown && !unknown->negative && unknown->text == "2x");
    CHECK(cursiv::ast_cast<PunctValue>(values[2]) &&
          cursiv::ast_cast<NumberLit>(values[3]));
    CHECK(cursiv::ast_cast<IdentValue>(values[4]) &&
          cursiv::ast_cast<GroupValue>(values[5]));
    CHECK(cursiv::ast_cast<UrlRef>(values[6]) &&
          cursiv::ast_cast<CalcExpr>(values[7]));
  }
  for (const auto& [source, expected] :
       {std::pair<std::string_view, std::string_view>{
            "@layer a{b{c:d}} .e{f:g;&:h{i:j}@k l;m:n}",
            "@layer{rule{c=1;}}rule{f=1;m=1;rule{i=1;}@k;}"},
        {"@a{}&&, &b, b&, &:c{} @a{b&{c:d}}", "@a{}rule{}@a{rule{c=1;}}"},
        {"a{b:hover{c:d} > e{} f:{g:h}; i:j}",
         "rule{f=1;i=1;rule{c=1;}rule{}}"},
        {"a{b:c \"{\" url({;}) /*{*/;d:e}", "rule{b=3;d=1;}"},
        {"--box:hover{color:red}", "rule{color=1;}"},
        {"a{--box:hover{color:red};color:blue}", "rule{--box=2;color=1;}"},
        {"a{--b:c:d{e:f};--g:{a: {b: 2}, c: 3}}", "rule{--b=4;--g=1;}"},
        {"@m{a b;c:d e:f}", "@m{value;value;c=4;}"}})
    CHECK(outline(parse(source).value) == expected);
  parse("@supports (--x:{a: b{c:d}}){a{b:c}}");
  // The start of a selector is no bare value.
  CHECK(!parser.parse("@m{.a}", cursiv::kNoCancel).diagnostics.empty());
  // `and(` is a function name.
  CHECK(!parser.parse("@import \"a\" screen and(b:c);", cursiv::kNoCancel)
             .diagnostics.empty());
}

}  // namespace css3_audit
