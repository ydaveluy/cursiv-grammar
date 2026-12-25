#include "lookup_cases.hpp"
// The smoke test of the language: every corpus document parses clean,
// features.less covers what the corpus never exercises (including a
// precedence probe read back at AST level), and example1.less is read back
// field by field to catch a converter that silently mismaps its value.

#include <initializer_list>
#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "detached_argument_cases.hpp"
#include "less/CoreServices.hpp"
#include "less/ast.hpp"
#include "resume_regressions.hpp"
#include "selector_order_cases.hpp"

namespace {

// A CommandStatement carrying exactly one bare atom: no `+`/`-`, no
// `*`/`/`/`%`. Returns it, or null if the shape does not hold.
const less::ast::Expr* bare_atom(const less::ast::CommandStatement& cmd) {
  if (cmd.terms.size() != 1 || cmd.terms[0]->op.has_value()) return nullptr;
  const less::ast::MulExpr* mul = cmd.terms[0]->operand;
  if (mul == nullptr || mul->terms.size() != 1 ||
      mul->terms[0]->op.has_value() || mul->terms[0]->items.size() != 1)
    return nullptr;
  return mul->terms[0]->items[0];
}

const char* const kExamples[] = {"example1.less", "theme.less",
                                 "variables.less"};

void adjacency_candidates(const cursiv::Parser& parser) {
  struct Case {
    const char* source;
    unsigned calls;
    unsigned atRules;
  };
  const Case cases[] = {{"@x ();", 0, 1},
                        {"@x( );", 0, 1},
                        {"@x();", 1, 0},
                        {"@x(); @x ();", 1, 1}};
  for (const auto& test : cases) {
    const auto result =
        cursiv::test::expectCleanParse(parser, test.source, test.source);
    unsigned calls = 0, atRules = 0;
    for (const auto* node : result.nodes()) {
      calls += cursiv::ast_cast<less::ast::DetachedCall>(node) != nullptr;
      atRules += cursiv::ast_cast<less::ast::AtRule>(node) != nullptr;
    }
    CHECK(calls == test.calls);
    CHECK(atRules == test.atRules);
  }
}

void guarded_rulesets(const cursiv::Parser& parser) {
  struct Case {
    const char* source;
    bool negated;
    bool comparison;
    less::ast::CompareOp op;
  };
  for (const auto& test :
       {Case{"a when (1=1){color:red;}", false, true, less::ast::CompareOp::eq},
        Case{".panel when not (@enabled=false){width:10px;}", true, true,
             less::ast::CompareOp::eq},
        Case{"& when (isnumber(1)){x:1;}", false, false,
             less::ast::CompareOp::eq},
        Case{"a when (1=>0){x:1;}", false, true, less::ast::CompareOp::ge},
        Case{"a when (1=<2){x:1;}", false, true, less::ast::CompareOp::le},
        Case{"outer{inner when (@size>0){x:1;}}", false, true,
             less::ast::CompareOp::gt}}) {
    const auto result =
        cursiv::test::expectCleanParse(parser, test.source, test.source);

    unsigned guards = 0;
    for (const auto* node : result.nodes()) {
      const auto* selector = cursiv::ast_cast<less::ast::Selector>(node);
      if (!selector || !selector->guard) continue;
      ++guards;
      const auto* guard = selector->guard;
      const auto* selectors =
          cursiv::ast_cast<less::ast::Selectors>(selector->parent);
      const auto* ruleset =
          selectors ? cursiv::ast_cast<less::ast::Ruleset>(selectors->parent)
                    : nullptr;
      CHECK(guard->parent == selector && guard->test &&
            guard->test->parent == guard && guard->test->left &&
            guard->test->left->parent == guard->test &&
            (test.comparison ? guard->test->right &&
                                   guard->test->right->parent == guard->test
                             : !guard->test->right) &&
            selectors && selectors->items.size() == 1 &&
            selectors->items[0] == selector && ruleset &&
            ruleset->selectors == selectors && ruleset->body &&
            ruleset->body->parent == ruleset);
      CHECK(guard->negated == test.negated && guard->test &&
            guard->test->op.has_value() == test.comparison &&
            (!test.comparison || *guard->test->op == test.op));
    }
    CHECK(guards == 1);
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, "a,b{color:red;}");
    const auto* sheet = cursiv::ast_cast<less::ast::Stylesheet>(result.value);
    const auto* ruleset =
        sheet && sheet->statements.size() == 1
            ? cursiv::ast_cast<less::ast::Ruleset>(sheet->statements[0])
            : nullptr;
    CHECK(ruleset && ruleset->selectors &&
          ruleset->selectors->items.size() == 2 &&
          !ruleset->selectors->items[0]->guard &&
          !ruleset->selectors->items[1]->guard);
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, ".m(@x) when (@x>0){x:@x;}");
    const less::ast::MixinDef* mixin = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* value = cursiv::ast_cast<less::ast::MixinDef>(node))
        mixin = value;
    CHECK(mixin && mixin->guard.size() == 1 &&
          mixin->guard[0]->parent == mixin);
  }
  for (const auto* source :
       {"a,b when (1=1){x:1;}", "a when (1=1),b{x:1;}",
        "a when (1=1),b when (1=1){x:1;}", "a when (){x:1;}",
        "a when (1=>){x:1;}", "a when (1=<){x:1;}", "a when (1=1) b{x:1;}"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<less::LessCoreServices,
                               less::LessSharedCoreServices,
                               less::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "@base : 10px; @media screen and (min-width: 10px) { a { width: (1 + "
        "1); } } @custom \"a;b\";");

    bool group = false, media = false, variable = false, quoted = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* e = cursiv::ast_cast<less::ast::ParenExpr>(node))
        group = e->value;
      if (const auto* a = cursiv::ast_cast<less::ast::AtRule>(node))
        media = media || (a->name == "media" && a->body &&
                          a->prelude.find("screen") != std::string_view::npos);
    }
    for (const auto* node : audit_result.nodes()) {
      if (const auto* v = cursiv::ast_cast<less::ast::VariableDecl>(node))
        variable = variable || (v->name && v->name->name == "base");
      if (const auto* a = cursiv::ast_cast<less::ast::AtRule>(node))
        quoted = quoted || (a->name == "custom" &&
                            a->prelude.find("a;b") != std::string_view::npos);
    }
    REQUIRE(group);
    REQUIRE(media);
    REQUIRE(variable);
    CHECK(quoted);
  }

  const auto language = cursiv::createLanguage<less::LessCoreServices,
                                               less::LessSharedCoreServices,
                                               less::install_core_module>();

  adjacency_candidates(*language.language.parser);
  guarded_rulesets(*language.language.parser);

  less_resume::run(language.language);
  less_selector_order_cases::run(language.language);
  less_lookup_cases::run(language.language);
  less_detached_arguments::run(language.language);
  for (const auto source :
       {"@dr:{color:red;};a{@dr();}", "@dr:{color:red;}a{@dr()}",
        ".m(){a{color:red;}}.m();", ".m(@a;@b){x:@a;y:@b;}a{.m(1;2)}",
        ".m(red){color:red;}a{.m(red);}", ".a:extend(.b){}",
        ".a:extend(all .b){}",
        "a{background:darken(@base,10%);color: lighten(@base,20%);}",
        "a{&:extend(.b);}", "a:nth-child(2n+1){color:red;}",
        ":is(.a,.b){color:red;}", ":not([disabled]){color:red;}",
        "[a^=b][a$=c][a*=d]{color:red;}", ".a[attr].b{color:red;}",
        "[a=b i]{color:red;}", "@import (optional) \"x.less\";",
        "@import \"x.css\" screen and (min-width:600px);"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "@dr:{color:red;};a{@dr()} .x:extend(.b all){} "
        "a:nth-child(2n+1)[attr].b{color:red;} @import (optional) \"x.css\" "
        "screen and (min-width:600px);");
    bool detached = false, call = false, extension = false, pseudo = false,
         attribute = false, media = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value =
              cursiv::ast_cast<less::ast::DetachedRulesetDecl>(node))
        detached |= value->name && value->name->name == "dr" && value->body;
      if (const auto* value = cursiv::ast_cast<less::ast::DetachedCall>(node))
        call |= value->target && value->target->name == "dr";
      if (const auto* value = cursiv::ast_cast<less::ast::ExtendElement>(node))
        extension |= value->targets.size() == 1 &&
                     value->targets[0]->option == "all" &&
                     value->targets[0]->selector &&
                     value->targets[0]->selector->elements.size() == 1;
      if (const auto* value = cursiv::ast_cast<less::ast::Pseudo>(node))
        pseudo |= value->name == "nth-child" && value->hasArguments &&
                  value->argumentValues &&
                  value->argumentValues->items.size() == 1;
      if (const auto* value = cursiv::ast_cast<less::ast::Selector>(node))
        attribute |=
            value->elements.size() == 4 &&
            cursiv::ast_cast<less::ast::NamedElement>(value->elements[0]) &&
            cursiv::ast_cast<less::ast::Pseudo>(value->elements[1]) &&
            cursiv::ast_cast<less::ast::Attrib>(value->elements[2]) &&
            cursiv::ast_cast<less::ast::Attrib>(value->elements[2])->name ==
                "attr" &&
            cursiv::ast_cast<less::ast::NamedElement>(value->elements[3]);
      if (const auto* value = cursiv::ast_cast<less::ast::Import>(node))
        media |= value->options.size() == 1 &&
                 value->options[0] == less::ast::ImportOption::optional_ &&
                 value->mediaQuery == "screen and (min-width:600px)";
    }

    REQUIRE(detached);
    REQUIRE(call);
    REQUIRE(extension);
    REQUIRE(pseudo);
    REQUIRE(attribute);
    CHECK(media);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "@x(); @x (); @x( ); @1-x:1; a{x:@1-x;}");
    unsigned calls = 0, atRules = 0;
    for (const auto* node : result.nodes()) {
      calls += cursiv::ast_cast<less::ast::DetachedCall>(node) != nullptr;
      atRules += cursiv::ast_cast<less::ast::AtRule>(node) != nullptr;
    }

    CHECK(calls == 1);
    CHECK(atRules == 2);
  }
  for (const auto source :
       {"@ x:1;", "@@x:1;", "@@x();", "a{x:@@@x;}", ".@{ x }{}", "[a i]{}"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "a{.m(1,2;3);}");
    bool groups = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<less::ast::MixinRef>(node))
        groups |= value->args.empty() && value->argumentGroups.size() == 2 &&
                  value->argumentGroups[0]->items.size() == 2 &&
                  value->argumentGroups[1]->items.size() == 1;
    }

    CHECK(groups);
  }
  {
    const auto result =
        language.language.parser->parse(".a:extend(all){}", cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<less::ast::Stylesheet>();
    CHECK(root != nullptr);
  }

  // features.less: every construct not in the corpus.
  {
    const std::string text = cursiv::test::readFile(CURSIV_FEATURES_SAMPLE);
    REQUIRE(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<less::ast::Stylesheet>();
    REQUIRE(root != nullptr);
    const auto& sheet = *root;
    REQUIRE(sheet.statements.size() >= 5);

    // .precedence: 2 + 3*4, 10 - 2*3, 2-3-4 -- confirms `*` binds tighter
    // than `+`/`-`, and `+`/`-` chain left-associatively.
    const less::ast::Ruleset* precedence = nullptr;
    for (const auto* const stmt : sheet.statements) {
      if (stmt->type != &cursiv::kAstTypeTag<less::ast::Ruleset>) continue;
      const auto& rs = *static_cast<const less::ast::Ruleset*>(stmt);
      if (rs.selectors == nullptr || rs.selectors->items.size() != 1 ||
          rs.selectors->items[0]->elements.size() != 1 ||
          rs.selectors->items[0]->elements[0]->type !=
              &cursiv::kAstTypeTag<less::ast::NamedElement>)
        continue;
      const auto& elem = *static_cast<const less::ast::NamedElement*>(
          rs.selectors->items[0]->elements[0]);
      if (elem.name != nullptr && elem.name->parts.size() == 1 &&
          std::holds_alternative<std::string_view>(elem.name->parts[0]) &&
          std::get<std::string_view>(elem.name->parts[0]) == ".precedence") {
        precedence = &rs;
        break;
      }
    }
    REQUIRE(precedence != nullptr);
    REQUIRE(precedence->body != nullptr);
    REQUIRE(precedence->body->items.size() == 3);

    auto property_value = [&](int i) -> const less::ast::CommandStatement* {
      const auto* const p =
          std::get_if<less::ast::Property*>(&precedence->body->items[i]);
      if (p == nullptr || *p == nullptr || (*p)->value == nullptr ||
          (*p)->value->items.size() != 1)
        return nullptr;
      return (*p)->value->items[0];
    };

    // a: 2 + 3 * 4 -- one "+" term, whose operand is a two-term MulExpr
    // (3, *4): `*` nests inside `+`, not a flat sibling of it.
    const less::ast::CommandStatement* const a = property_value(0);
    REQUIRE(a != nullptr);
    REQUIRE(a->terms.size() == 2);
    REQUIRE(!a->terms[0]->op.has_value());
    CHECK(a->terms[1]->op == less::ast::MathOp::plus);
    REQUIRE(a->terms[0]->operand != nullptr);
    REQUIRE(a->terms[0]->operand->terms.size() == 1);
    REQUIRE(a->terms[1]->operand != nullptr);
    REQUIRE(a->terms[1]->operand->terms.size() == 2);
    CHECK(a->terms[1]->operand->terms[1]->op == less::ast::MathOp::times);

    // b: 10 - 2 * 3 -- symmetric, "-" instead of "+".
    const less::ast::CommandStatement* const b = property_value(1);
    REQUIRE(b != nullptr);
    REQUIRE(b->terms.size() == 2);
    CHECK(b->terms[1]->op == less::ast::MathOp::minus);
    REQUIRE(b->terms[1]->operand != nullptr);
    REQUIRE(b->terms[1]->operand->terms.size() == 2);
    CHECK(b->terms[1]->operand->terms[1]->op == less::ast::MathOp::times);

    // c: 2 - 3 - 4 -- three flat, left-associative "-" terms: nesting on
    // the right would instead read 2 - (3 - 4), a different value.
    const less::ast::CommandStatement* const c = property_value(2);
    REQUIRE(c != nullptr);
    REQUIRE(c->terms.size() == 3);
    REQUIRE(!c->terms[0]->op.has_value());
    CHECK(c->terms[1]->op == less::ast::MathOp::minus);
    CHECK(c->terms[2]->op == less::ast::MathOp::minus);
  }

  // What follows a name tells a rule, a mixin, a call, a property or an
  // at-rule.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "h1, #a > .b { w: 10px } h1:hover { h: 10 px } .m(@x) { a: 1 } .m(2);"
        "@media print { .c { .m(3); @r(); @r() } } @a.b(); @-.b c; @r ();");

    unsigned rules = 0, mixins = 0, calls = 0, properties = 0, detached = 0;
    std::string units, atRules;
    for (const auto* node : result.nodes()) {
      rules += cursiv::ast_cast<less::ast::Ruleset>(node) != nullptr;
      mixins += cursiv::ast_cast<less::ast::MixinDef>(node) != nullptr;
      calls += cursiv::ast_cast<less::ast::MixinRef>(node) != nullptr;
      properties += cursiv::ast_cast<less::ast::Property>(node) != nullptr;
      detached += cursiv::ast_cast<less::ast::DetachedCall>(node) != nullptr;
      if (const auto* m = cursiv::ast_cast<less::ast::Measurement>(node))
        units += "[" + std::string(m->unit) + "]";
      if (const auto* rule = cursiv::ast_cast<less::ast::AtRule>(node))
        atRules += std::string(rule->name) + "|" + std::string(rule->prelude) +
                   (rule->body != nullptr ? "{} " : "; ");
    }
    CHECK(rules == 3);
    CHECK(mixins == 1);
    CHECK(calls == 2);
    CHECK(properties == 3);
    CHECK(detached == 2);
    CHECK(units == "[px][][][][]");
    CHECK(atRules == "media|print {} a.b|(); -.b|c; r|(); ");
    cursiv::test::expectCleanParse(*language.language.parser, "a:b when (@x);");
  }

  // Leading-dot numbers, negated values, escapes and name tails.
  {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser,
                                       "mark { p: .2em; m: 0 -@x; s: 3px - @x; "
                                       "t: (1)-@x; n: -(1); h: 1px \\9; "
                                       "k: 2px\\9; u: 4px-@x; c: 5 /**/-@x; "
                                       "l: #a.2b[c] -@r[c] }"
                                       ".col-@{c}-1 { a: b }");

    std::string units, escapes;
    unsigned negatives = 0, subtractions = 0, nameParts = 0, lookups = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* m = cursiv::ast_cast<less::ast::Measurement>(node))
        units +=
            std::to_string(m->value).substr(0, 3) + std::string(m->unit) + " ";
      negatives += cursiv::ast_cast<less::ast::Negative>(node) != nullptr;
      lookups += cursiv::ast_cast<less::ast::NamespaceValue>(node) != nullptr;
      if (const auto* term = cursiv::ast_cast<less::ast::AddTerm>(node))
        subtractions += term->op == less::ast::MathOp::minus;
      if (const auto* name = cursiv::ast_cast<less::ast::Name>(node)) {
        if (name->parts.size() == 3)
          nameParts += std::get<std::string_view>(name->parts[2]) == "-1";
        if (const auto* text = std::get_if<std::string_view>(&name->parts[0]);
            text != nullptr && text->starts_with('\\'))
          escapes += std::string(*text) + " ";
      }
    }
    CHECK(units == "0.2em 0.0 3.0px 1.0 1.0 1.0px 2.0px 4.0px 5.0 ");
    CHECK(negatives == 3);
    CHECK(subtractions == 4);
    CHECK(lookups == 2);
    CHECK(nameParts == 1);
    CHECK(escapes == "\\9 \\9 ");
  }

  // example1.less, read back field by field: two variable declarations,
  // then two rulesets whose property values reference them.
  const std::string text = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/example1.less");
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto& sheet = *static_cast<const less::ast::Stylesheet*>(result.value);
  REQUIRE(sheet.statements.size() == 4);

  REQUIRE(sheet.statements[0]->type ==
          &cursiv::kAstTypeTag<less::ast::VariableDecl>);
  const auto& decl0 =
      *static_cast<const less::ast::VariableDecl*>(sheet.statements[0]);
  REQUIRE(decl0.name != nullptr);
  CHECK(decl0.name->name == "primarycolor");
  REQUIRE(decl0.value != nullptr);
  REQUIRE(decl0.value->items.size() == 1);
  const less::ast::CommandStatement& cmd0 = *decl0.value->items[0];
  const less::ast::Expr* const atom0 = bare_atom(cmd0);
  REQUIRE(atom0 != nullptr);
  REQUIRE(atom0->type == &cursiv::kAstTypeTag<less::ast::ColorLit>);
  const auto& color0 = *static_cast<const less::ast::ColorLit*>(atom0);
  CHECK(color0.value == "#FF7F50");

  REQUIRE(sheet.statements[2]->type ==
          &cursiv::kAstTypeTag<less::ast::Ruleset>);
  const auto& h1 = *static_cast<const less::ast::Ruleset*>(sheet.statements[2]);
  REQUIRE(h1.selectors != nullptr);
  REQUIRE(h1.selectors->items.size() == 1);
  REQUIRE(h1.selectors->items[0]->elements.size() == 1);
  const auto& h1Elem = *static_cast<const less::ast::NamedElement*>(
      h1.selectors->items[0]->elements[0]);
  REQUIRE(h1Elem.name != nullptr);
  REQUIRE(h1Elem.name->parts.size() == 1);
  CHECK(std::get<std::string_view>(h1Elem.name->parts[0]) == "h1");

  REQUIRE(h1.body != nullptr);
  REQUIRE(h1.body->items.size() == 1);
  const auto* const propPtr =
      std::get_if<less::ast::Property*>(&h1.body->items[0]);
  REQUIRE(propPtr != nullptr);
  REQUIRE(*propPtr != nullptr);
  const less::ast::Property& color = **propPtr;
  REQUIRE(color.value != nullptr);
  REQUIRE(color.value->items.size() == 1);
  const less::ast::Expr* const valueNode = bare_atom(*color.value->items[0]);
  REQUIRE(valueNode != nullptr);
  REQUIRE(valueNode->type == &cursiv::kAstTypeTag<less::ast::VarValue>);
  const auto& varRef = *static_cast<const less::ast::VarValue*>(valueNode);
  REQUIRE(varRef.name != nullptr);
  CHECK(varRef.name->name == "primarycolor");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("less_grammar_test");
}
