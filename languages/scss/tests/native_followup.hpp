#pragma once
#include <algorithm>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "scss/ast.hpp"
namespace native_followup {
namespace ast = scss::ast;
template <class T>
const T* as(const cursiv::AstNode* node) {
  return node && node->type == &cursiv::kAstTypeTag<T>
             ? static_cast<const T*>(node)
             : nullptr;
}
inline void run(const auto& services) {
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *services.language.parser,
        "$flags: 1, 2, 3 !default !global !default; "
        "@media (width: 1px) or (height: 2px) or (color: red) { .x { a: b; } "
        "}");
    const ast::VariableDeclaration* variable = nullptr;
    const ast::ListValue* list = nullptr;
    const ast::MediaQuery* media = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* n = cursiv::ast_cast<ast::VariableDeclaration>(node))
        variable = n;
      if (const auto* n = cursiv::ast_cast<ast::ListValue>(node)) list = n;
      if (const auto* n = cursiv::ast_cast<ast::MediaQuery>(node)) media = n;
    }
    CHECK(variable && variable->isDefault() && variable->isGlobal() &&
          variable->modifiers.size() == 3 &&
          variable->modifiers[2] == ast::VariableModifier::isDefault && list &&
          list->items.size() == 3 && list->separators.size() == 2 &&
          list->commaSeparated() && media && media->joinedByOr &&
          media->expressions.size() == 3);
  }
  const std::string source =
      "$x: 1 !global !default; $y: 2 !default !global; "
      ".a { first: url(https://exemple.fr/café.svg); empty: url(); "
      "missing: null; remainder: 10 % 3; equality: null == null; }";
  const auto result =
      cursiv::test::expectCleanParse(*services.language.parser, source);

  const auto* sheet = result.template valueAs<ast::Stylesheet>();
  CHECK(sheet && sheet->statements.size() == 3);
  const auto* rule = sheet && sheet->statements.size() == 3
                         ? as<ast::Ruleset>(sheet->statements[2])
                         : nullptr;
  if (sheet && sheet->statements.size() == 3) {
    for (std::size_t i = 0; i < 2; ++i) {
      const auto* variable = as<ast::VariableDeclaration>(sheet->statements[i]);
      CHECK(variable && variable->isDefault() && variable->isGlobal());
    }
  }
  CHECK(rule && rule->body && rule->body->statements.size() == 5);
  if (rule && rule->body && rule->body->statements.size() == 5) {
    const auto value = [&](std::size_t i) -> const ast::ComponentValue* {
      const auto* property =
          as<ast::PropertyDeclaration>(rule->body->statements[i]);
      return property && property->value.size() == 1 ? property->value[0]
                                                     : nullptr;
    };
    const auto* url = as<ast::UrlRef>(value(0));
    const auto* empty = as<ast::UrlRef>(value(1));
    const auto* modulo = as<ast::BinaryExpr>(value(3));
    const auto* equality = as<ast::BinaryExpr>(value(4));
    CHECK(url && url->value == "https://exemple.fr/café.svg" && empty &&
          empty->value.empty());
    CHECK(as<ast::NullLit>(value(2)) && modulo &&
          modulo->op == ast::Op::modulo && equality &&
          equality->op == ast::Op::eq && as<ast::NullLit>(equality->left) &&
          as<ast::NullLit>(equality->right));
  }
  {
    const auto value = cursiv::test::expectCleanParse(
        *services.language.parser,
        ".a{raw:url(/*comment*/); quoted:url(/*lead*/\"a\"/*tail*/); "
        "spaced:url (foo); bare:calc url rgba format repeat if}");
    const auto* root = value.template valueAs<ast::Stylesheet>();
    const auto* rule = root && root->statements.size() == 1
                           ? as<ast::Ruleset>(root->statements[0])
                           : nullptr;
    CHECK(rule && rule->body && rule->body->statements.size() == 4);
    if (rule && rule->body && rule->body->statements.size() == 4) {
      const auto* raw = as<ast::PropertyDeclaration>(rule->body->statements[0]);
      const auto* quoted =
          as<ast::PropertyDeclaration>(rule->body->statements[1]);
      const auto* spaced =
          as<ast::PropertyDeclaration>(rule->body->statements[2]);
      const auto* rawUrl = raw && raw->value.size() == 1
                               ? as<ast::UrlRef>(raw->value[0])
                               : nullptr;
      const auto* quotedUrl = quoted && quoted->value.size() == 1
                                  ? as<ast::UrlRef>(quoted->value[0])
                                  : nullptr;
      CHECK(rawUrl && rawUrl->value == "/*comment*/" && quotedUrl &&
            quotedUrl->value == "a");
      CHECK(spaced && spaced->value.size() == 2 &&
            as<ast::IdentValue>(spaced->value[0]) &&
            as<ast::ParenGroup>(spaced->value[1]));
    }
  }
  {
    auto document = services.shared->documentFactory->fromString(
        "m.$x:1 !global;", "memory:scss/global.scss", cursiv::kNoCancel);
    const auto diagnostics =
        services.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    bool found = false;
    for (const auto& diagnostic : diagnostics)
      found |= diagnostic.code && *diagnostic.code == "scss.variable.global";
    CHECK(found);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *services.language.parser, "@warn 1 + 2; @error (1, 2);");
    const auto* root = result.template valueAs<ast::Stylesheet>();
    const auto* warn = root && root->statements.size() == 2
                           ? as<ast::WarnDeclaration>(root->statements[0])
                           : nullptr;
    const auto* error = root && root->statements.size() == 2
                            ? as<ast::ErrorDeclaration>(root->statements[1])
                            : nullptr;
    CHECK(warn && as<ast::BinaryExpr>(warn->message) && error &&
          as<ast::ListValue>(error->message));
  }
  {
    struct ForwardCase {
      const char* source;
      const char* prefix;
      ast::ForwardVisibility visibility;
      std::size_t names, variables, configured;
    };
    for (const auto probe :
         {ForwardCase{"@forward \"mod\" as ui-*;", "ui-",
                      ast::ForwardVisibility::all, 0, 0, 0},
          ForwardCase{"@forward \"mod\" show $tone, mix, fun;", "",
                      ast::ForwardVisibility::show, 2, 1, 0},
          ForwardCase{"@forward \"mod\" hide $tone, helper;", "",
                      ast::ForwardVisibility::hide, 1, 1, 0},
          ForwardCase{"@forward \"mod\" HIDE $tone, helper;", "",
                      ast::ForwardVisibility::hide, 1, 1, 0},
          ForwardCase{"@forward \"mod\" as ui-* show $ui-tone, ui-mix with "
                      "($tone: red !default, $gap: 2px);",
                      "ui-", ast::ForwardVisibility::show, 1, 1, 2},
          ForwardCase{"@forward \"mod\" AS ui-* sHoW $ui-tone, ui-mix WiTh "
                      "($tone: red !default, $gap: 2px);",
                      "ui-", ast::ForwardVisibility::show, 1, 1, 2},
          ForwardCase{"@forward \"mod\" with ($tone: red blue, $gap: (1px, "
                      "2px), $map: (small: 1px, big: 2px),);",
                      "", ast::ForwardVisibility::all, 0, 0, 3}}) {
      const auto result = cursiv::test::expectCleanParse(
          *services.language.parser, probe.source);
      const auto* sheet = result.template valueAs<ast::Stylesheet>();
      const auto* forward =
          sheet && sheet->statements.size() == 1
              ? as<ast::ImportDeclaration>(sheet->statements[0])
              : nullptr;
      const auto* path = forward ? as<ast::StringLit>(forward->path) : nullptr;
      REQUIRE(result.cst().text() == probe.source && forward &&
              forward->kind == ast::ImportKind::forward && path &&
              path->value == "mod" &&
              forward->hasAs == (*probe.prefix != '\0') && !forward->asModule &&
              forward->asName == probe.prefix &&
              forward->forwardVisibility == probe.visibility &&
              forward->forwardedNames.size() == probe.names &&
              forward->forwardedVariables.size() == probe.variables &&
              forward->hasWith == (probe.configured != 0) &&
              forward->withArgs.size() == probe.configured &&
              forward->morePaths.empty() && forward->modifiers.empty() &&
              forward->media.empty());
      CHECK(path->parent == forward);
      for (const auto* parameter : forward->withArgs) {
        CHECK(parameter && parameter->parent == forward && parameter->value &&
              parameter->value->parent == parameter &&
              parameter->defaultValue &&
              parameter->defaultValue->parent == parameter);
      }
      if (probe.variables) {
        CHECK(forward->forwardedVariables[0] ==
              (probe.configured ? "ui-tone" : "tone"));
        CHECK(forward->forwardedNames[0] ==
              (probe.configured                                   ? "ui-mix"
               : probe.visibility == ast::ForwardVisibility::show ? "mix"
                                                                  : "helper"));
        if (probe.names == 2) CHECK(forward->forwardedNames[1] == "fun");
      }
      if (probe.configured) {
        const auto* first = forward->withArgs[0];
        const auto* variable =
            first ? as<ast::VariableRef>(first->value) : nullptr;
        CHECK(first && first->parent == forward && variable &&
              variable->name == "tone" && variable->parent == first &&
              first->defaultValue && !first->isRest &&
              first->prio == (probe.configured == 2 ? ast::Prio::default_
                                                    : ast::Prio::none));
        const auto* second = forward->withArgs[1];
        const auto* secondName =
            second ? as<ast::VariableRef>(second->value) : nullptr;
        CHECK(second && secondName && secondName->name == "gap" &&
              second->defaultValue && second->prio == ast::Prio::none);
        if (probe.configured == 3) {
          const auto* spaceList =
              first ? as<ast::ListValue>(first->defaultValue) : nullptr;
          const auto* commaList =
              second ? as<ast::ListValue>(second->defaultValue) : nullptr;
          const auto* third = forward->withArgs[2];
          const auto* map =
              third ? as<ast::MapValue>(third->defaultValue) : nullptr;
          CHECK(spaceList && spaceList->items.size() == 2 &&
                !spaceList->commaSeparated() && commaList &&
                commaList->items.size() == 2 && commaList->commaSeparated() &&
                map && map->entries.size() == 2);
        }
      }
    }
    for (const auto* source :
         {"@forward \"mod\" as *;", "@forward \"mod\" as ui-;",
          "@forward \"mod\" as ui- *;", "@forward \"mod\" show;",
          "@forward \"mod\" show $tone hide helper;",
          "@forward \"mod\" show $tone,;", "@forward \"mod\" with ();",
          "@forward \"mod\" with (tone: red);",
          "@forward \"mod\" with ($tone);",
          "@forward \"mod\" with ($tone: red !global);",
          "@forward \"mod\" with ($tone: if(true, red, blue) !default "
          "!default);",
          "@forward \"mod\" with ($tone: if(true, red, blue) !default red);",
          "@forward \"mod\" with ($tone: red !DEFAULT);"}) {
      const auto result =
          services.language.parser->parse(source, cursiv::kNoCancel);
      CHECK(!result.accepted || result.cst().recovered() ||
            !result.diagnostics.empty());
    }
    const auto unknown = cursiv::test::expectCleanParse(
        *services.language.parser, "@forwarded \"mod\";");
    const auto* root = unknown.template valueAs<ast::Stylesheet>();
    const auto* at = root && root->statements.size() == 1
                         ? as<ast::AtStatementDeclaration>(root->statements[0])
                         : nullptr;
    CHECK(at && at->name == "forwarded");
  }
  {
    enum class ValueKind { important, list, conditional };
    struct ConfigurationCase {
      const char* source;
      ValueKind value;
      ast::Prio guard;
      ast::Prio ifPriority;
    };
    // Root Sass1.93.2 preflight proves !important is an expression value,
    // whereas !default is the enclosing configured variable's guard.
    for (const auto probe :
         {ConfigurationCase{"@forward \"mod\" with ($tone: red !important);",
                            ValueKind::list, ast::Prio::none, ast::Prio::none},
          ConfigurationCase{"@forward \"mod\" with ($tone: !important);",
                            ValueKind::important, ast::Prio::none,
                            ast::Prio::none},
          ConfigurationCase{"@forward \"mod\" with ($tone: !ImPoRtAnT);",
                            ValueKind::important, ast::Prio::none,
                            ast::Prio::none},
          ConfigurationCase{
              "@forward \"mod\" with ($tone: red ! /*keep*/ ImPoRtAnT);",
              ValueKind::list, ast::Prio::none, ast::Prio::none},
          ConfigurationCase{
              "@forward \"mod\" with ($tone: if(true, red, blue) !important);",
              ValueKind::conditional, ast::Prio::none, ast::Prio::important},
          ConfigurationCase{
              "@forward \"mod\" with ($tone: if(true, red, blue) !default);",
              ValueKind::conditional, ast::Prio::default_, ast::Prio::none},
          ConfigurationCase{
              "@forward \"mod\" with ($tone: red !important !default);",
              ValueKind::list, ast::Prio::default_, ast::Prio::none}}) {
      const auto result = cursiv::test::expectCleanParse(
          *services.language.parser, probe.source);
      const auto* sheet = result.template valueAs<ast::Stylesheet>();
      const auto* forward =
          sheet && sheet->statements.size() == 1
              ? as<ast::ImportDeclaration>(sheet->statements[0])
              : nullptr;
      const auto* parameter = forward && forward->withArgs.size() == 1
                                  ? forward->withArgs[0]
                                  : nullptr;
      const auto* variable =
          parameter ? as<ast::VariableRef>(parameter->value) : nullptr;
      REQUIRE(forward && forward->kind == ast::ImportKind::forward &&
              forward->hasWith && parameter && parameter->prio == probe.guard &&
              parameter->parent == forward && variable &&
              variable->name == "tone" && variable->parent == parameter &&
              parameter->defaultValue &&
              parameter->defaultValue->parent == parameter);
      if (probe.value == ValueKind::conditional) {
        const auto* value = as<ast::IfExpr>(parameter->defaultValue);
        CHECK(value && value->parent == parameter &&
              value->prio == probe.ifPriority && value->condition &&
              value->thenValue && value->elseValue &&
              value->condition->parent == value &&
              value->thenValue->parent == value &&
              value->elseValue->parent == value);
      } else {
        const auto* list = as<ast::ListValue>(parameter->defaultValue);
        const auto* important =
            probe.value == ValueKind::important
                ? as<ast::PrioValue>(parameter->defaultValue)
            : list && list->items.size() == 2
                ? as<ast::PrioValue>(list->items[1])
                : nullptr;
        const auto* red = list && list->items.size() == 2
                              ? as<ast::IdentValue>(list->items[0])
                              : nullptr;
        CHECK(important && !important->isDefault &&
              (probe.value == ValueKind::important ||
               (list && !list->commaSeparated() && red && red->name == "red" &&
                red->parent == list && important->parent == list)));
      }
    }
    const auto result = cursiv::test::expectCleanParse(
        *services.language.parser,
        "$v: if(true, red, blue) !default; $w: if(false, red, blue) !default "
        "!global;");
    const auto* sheet = result.template valueAs<ast::Stylesheet>();
    CHECK(sheet && sheet->statements.size() == 2);
    if (sheet && sheet->statements.size() == 2) {
      for (std::size_t i = 0; i < 2; ++i) {
        const auto* variable =
            as<ast::VariableDeclaration>(sheet->statements[i]);
        const auto* value =
            variable ? as<ast::IfExpr>(variable->value) : nullptr;
        CHECK(variable && variable->isDefault() &&
              variable->isGlobal() == (i == 1) && value &&
              value->prio == ast::Prio::none && value->parent == variable);
      }
    }
    const auto imports = cursiv::test::expectCleanParse(
        *services.language.parser,
        "@use \"mod\" as ns with ($tone: red); @import \"print.css\" screen;");
    const auto* imported = imports.template valueAs<ast::Stylesheet>();
    const auto* use = imported && imported->statements.size() == 2
                          ? as<ast::ImportDeclaration>(imported->statements[0])
                          : nullptr;
    const auto* css = imported && imported->statements.size() == 2
                          ? as<ast::ImportDeclaration>(imported->statements[1])
                          : nullptr;
    CHECK(use && use->kind == ast::ImportKind::use && use->hasAs &&
          use->asName == "ns" && use->hasWith && use->withArgs.size() == 1 &&
          use->forwardedNames.empty() && use->forwardedVariables.empty() &&
          css && css->kind == ast::ImportKind::import_ &&
          css->media.size() == 1 && css->forwardedNames.empty() &&
          css->forwardedVariables.empty());
  }
  const auto pseudo = cursiv::test::expectCleanParse(
      *services.language.parser, "a:null:hover{v:1} a:url(foo):hover{v:1}");
  const auto* p = pseudo.template valueAs<ast::Stylesheet>();
  CHECK(p && p->statements.size() == 2 && as<ast::Ruleset>(p->statements[0]) &&
        as<ast::Ruleset>(p->statements[1]));
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *services.language.parser,
        "$w:hover; $m: (a b: c d, e: f); $v: g(b, c d, $x: e f); "
        ".x:hover::before { a:hover; b: hover { c: d; } } "
        "$grid: repeat(var(--columns, 2), 1fr); "
        "$size: repeat(3, 10px); $custom: ns.repeat(3, 1fr);");
    const auto* tree = parsed.template valueAs<ast::Stylesheet>();
    REQUIRE(tree && tree->statements.size() == 7);
    const auto value = [&](std::size_t i) {
      const auto* variable = as<ast::VariableDeclaration>(tree->statements[i]);
      return variable ? variable->value : nullptr;
    };
    const auto spaced = [](const ast::ComponentValue* node) {
      const auto* list = as<ast::ListValue>(node);
      return list && list->items.size() == 2 && !list->commaSeparated();
    };
    CHECK(as<ast::IdentValue>(value(0)));
    const auto* repeat = as<ast::RepeatCall>(value(4));
    REQUIRE(repeat && repeat->freqUnit == "fr");
    const auto* columns = as<ast::FunctionCall>(repeat->value);
    const auto* count = as<ast::NumberLit>(repeat->count);
    CHECK(columns && columns->name == "var" && columns->args.size() == 2);
    CHECK(count && count->magnitude == 1);
    const auto* size = as<ast::FunctionCall>(value(5));
    const auto* custom = as<ast::FunctionCall>(value(6));
    CHECK(size && size->name == "repeat" && size->args.size() == 2);
    CHECK(custom && custom->nsPrefix == "ns" && custom->name == "repeat");
    const auto* map = as<ast::MapValue>(value(1));
    CHECK(map && map->entries.size() == 2 && spaced(map->entries[0]->key) &&
          spaced(map->entries[0]->value) &&
          as<ast::IdentValue>(map->entries[1]->value));
    const auto* call = as<ast::FunctionCall>(value(2));
    CHECK(call && call->args.size() == 3 &&
          as<ast::IdentValue>(call->args[0]->value) &&
          spaced(call->args[1]->value) && spaced(call->args[2]->defaultValue));
    const auto* style = as<ast::Ruleset>(tree->statements[3]);
    REQUIRE(style && style->body && style->body->statements.size() == 2);
    const auto& items = style->selectors->selectors[0]->sequences[0]->items;
    const auto* before =
        items.size() == 3 ? as<ast::PseudoSelector>(items[2]) : nullptr;
    CHECK(before && before->isElement && before->name == "before");
    const auto* flat = as<ast::PropertyDeclaration>(style->body->statements[0]);
    const auto* nested =
        as<ast::PropertyDeclaration>(style->body->statements[1]);
    CHECK(flat && flat->value.size() == 1 && !flat->nestedBlock);
    CHECK(nested && nested->value.size() == 1 && nested->nestedBlock &&
          nested->nestedBlock->statements.size() == 1);
  }
  // Arguments are apart by commas: a sign between two blanks subtracts.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *services.language.parser,
        "a { b: f($i - 1, 1 -1, 2 $i - 1,); @include m($i - 1); }");
    std::string values;
    for (const auto* node : parsed.nodes())
      if (const auto* parameter = cursiv::ast_cast<ast::Parameter>(node))
        values += as<ast::BinaryExpr>(parameter->value)  ? "- "
                  : as<ast::ListValue>(parameter->value) ? "list "
                                                         : "? ";
    CHECK(values == "- list list - ");
    for (const auto* source :
         {"a { b: f($x: 1 $y: 2); }", "a { @include m($x: 1 $y: 2); }",
          "@function f($a:1 $b:2) { }"})
      CHECK(!services.language.parser->parse(source, cursiv::kNoCancel)
                 .diagnostics.empty());
  }
  // A map is an item of a list wherever a list may stand.
  for (const auto* source :
       {"a { b: f($a (b: c)); }", "a { b: f((b: c) 1); }",
        "a { b: f((b: c) (d: e)); }", "a { @include m(1 (a: b)); }",
        "@mixin m($a: a b (c: d)) { x: y }", "$x: 1, (b: c);",
        "$x: ((b: c), (d: e));"}) {
    const auto parsed =
        cursiv::test::expectCleanParse(*services.language.parser, source);
    CHECK(std::ranges::any_of(parsed.nodes(), [](const auto* node) {
      return as<ast::MapValue>(node) && as<ast::ListValue>(node->parent);
    }));
  }
  // What is glued to an interpolation is part of its name.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *services.language.parser, "a { b: c(#{$p}x); d: c(#{$p}x y); }");
    std::string units;
    for (const auto* node : parsed.nodes())
      if (const auto* name = cursiv::ast_cast<ast::Interpolation>(node))
        units += std::string(name->trailingUnit) + ' ';
    CHECK(units == "x x ");
  }
  // A comma ends the value of a map entry: what follows needs its own `:`.
  CHECK(!services.language.parser->parse("$m: (a: b, c);", cursiv::kNoCancel)
             .diagnostics.empty());
}
}  // namespace native_followup
