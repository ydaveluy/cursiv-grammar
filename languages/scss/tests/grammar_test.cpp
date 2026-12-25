
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "custom_property_cases.hpp"
#include "extend_cases.hpp"
#include "native_followup.hpp"
#include "scss/CoreServices.hpp"
#include "scss/ast.hpp"
// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics, a Stylesheet at the root -- and a few real
// field values, not just structure, read back right from one of them.

#include <filesystem>
#include <string>

#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"

namespace {

namespace fs = std::filesystem;

template <class T>
bool is(const cursiv::AstNode* node) {
  return node != nullptr && node->type == &cursiv::kAstTypeTag<T>;
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<scss::ScssCoreServices,
                                               scss::ScssSharedCoreServices,
                                               scss::install_core_module>();
  // Keyword-shaped pseudo names must retain the selector AST, including
  // when another pseudo follows. A successful nested-property parse would
  // silently lose the selector even without a recovery diagnostic.
  const struct {
    const char* text;
    std::string_view firstName;
    std::size_t pseudos;
  } selectorCases[] = {
      {"a:not([href]):not([class]) {}", "not", 2},
      {"a:not([href]) { &, &:hover { color: inherit; } }", "not", 1},
      {"a:from:to {}", "from", 2},
      {"a:calc(1):hover {}", "calc", 2},
      {"a:true:hover {}", "true", 2}};
  for (const auto& c : selectorCases) {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  c.text, c.text);

    REQUIRE(is<scss::ast::Stylesheet>(r.value));
    const auto* sheet = static_cast<const scss::ast::Stylesheet*>(r.value);
    REQUIRE(sheet->statements.size() == 1);
    REQUIRE(is<scss::ast::Ruleset>(sheet->statements[0]));
    const auto* rule =
        static_cast<const scss::ast::Ruleset*>(sheet->statements[0]);
    REQUIRE(rule->selectors != nullptr);
    REQUIRE(rule->selectors->selectors.size() == 1);
    REQUIRE(rule->selectors->selectors[0]->sequences.size() == 1);
    const auto* sequence = rule->selectors->selectors[0]->sequences[0];
    REQUIRE(sequence->items.size() == c.pseudos);
    REQUIRE(is<scss::ast::PseudoSelector>(sequence->items[0]));
    const auto* pseudo =
        static_cast<const scss::ast::PseudoSelector*>(sequence->items[0]);
    CHECK(pseudo->name == c.firstName);
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        ".a { margin: auto { bottom: 10px; } "
        "transition: { property: font-size; } }");

    REQUIRE(is<scss::ast::Stylesheet>(r.value));
    const auto* sheet = static_cast<const scss::ast::Stylesheet*>(r.value);
    REQUIRE(sheet->statements.size() == 1);
    REQUIRE(is<scss::ast::Ruleset>(sheet->statements[0]));
    const auto* rule =
        static_cast<const scss::ast::Ruleset*>(sheet->statements[0]);
    REQUIRE(rule->body != nullptr);
    REQUIRE(rule->body->statements.size() == 2);
    for (const auto* statement : rule->body->statements) {
      REQUIRE(is<scss::ast::PropertyDeclaration>(statement));
      const auto* property =
          static_cast<const scss::ast::PropertyDeclaration*>(statement);
      REQUIRE(property->nestedBlock != nullptr);
      CHECK(property->nestedBlock->statements.size() == 1);
    }
  }
  cursiv::test::expectCleanParse(
      *language.language.parser,
      "@for $i from $start + 1 through 5 { .x { width: $i; } }");
  cursiv::test::expectCleanParse(*language.language.parser,
                                 "@function f() { @return 1; @debug 2; }");
  {
    auto doc = language.shared->documentFactory->fromString(
        "@return 1;", "file:///audit.scss", cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<scss::ScssCoreServices,
                                               scss::ScssSharedCoreServices,
                                               scss::install_core_module>();

  native_followup::run(language);
  scss_extend_cases::run(*language.language.parser);
  scss_custom_cases::run(language.language);

  int count = 0;
  const fs::path root = fs::path(CURSIV_EXAMPLE_DIR) / "example";
  for (const fs::directory_entry& entry :
       fs::recursive_directory_iterator(root)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".scss")
      continue;
    ++count;

    const std::string text = cursiv::test::readFile(entry.path().string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    CHECK(is<scss::ast::Stylesheet>(result.value));
  }

  REQUIRE(count != 0);

  // A structural pass alone would not catch a converter that silently
  // yields the wrong value, so read a few fields back out of one document.
  {
    const fs::path path = root / "basic.scss";

    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "basic.scss");
    REQUIRE(is<scss::ast::Stylesheet>(result.value));
    const auto& sheet =
        *static_cast<const scss::ast::Stylesheet*>(result.value);

    const scss::ast::VariableDeclaration* black = nullptr;
    const scss::ast::PropertyDeclaration* backgroundColor = nullptr;
    for (const scss::ast::Statement* stmt : sheet.statements) {
      if (is<scss::ast::VariableDeclaration>(stmt)) {
        const auto* decl =
            static_cast<const scss::ast::VariableDeclaration*>(stmt);
        if (decl->name == "black") black = decl;
      } else if (is<scss::ast::Ruleset>(stmt)) {
        const auto* ruleset = static_cast<const scss::ast::Ruleset*>(stmt);
        if (ruleset->body == nullptr) continue;
        for (const scss::ast::Statement* inner : ruleset->body->statements) {
          if (!is<scss::ast::PropertyDeclaration>(inner)) continue;
          const auto* prop =
              static_cast<const scss::ast::PropertyDeclaration*>(inner);
          if (prop->property == "background-color") backgroundColor = prop;
        }
      }
    }

    CHECK(black != nullptr);
    if (black != nullptr) {
      CHECK(is<scss::ast::HexColorLit>(black->value));
      if (is<scss::ast::HexColorLit>(black->value)) {
        CHECK(static_cast<const scss::ast::HexColorLit*>(black->value)->text ==
              "#000");
      }
      CHECK(black->isDefault());
    }

    CHECK(backgroundColor != nullptr);
    if (backgroundColor != nullptr) {
      CHECK(backgroundColor->value.size() == 1 &&
            is<scss::ast::FunctionCall>(backgroundColor->value[0]));
      if (backgroundColor->value.size() == 1 &&
          is<scss::ast::FunctionCall>(backgroundColor->value[0])) {
        const auto* call = static_cast<const scss::ast::FunctionCall*>(
            backgroundColor->value[0]);
        CHECK(call->name == "var");
        if (call->name == "var") {
          CHECK(call->args.size() == 1 &&
                is<scss::ast::VariableRef>(call->args[0]->value));
          if (call->args.size() == 1 &&
              is<scss::ast::VariableRef>(call->args[0]->value)) {
            const auto* ref = static_cast<const scss::ast::VariableRef*>(
                call->args[0]->value);
            CHECK(ref->isCustomProperty && ref->name == "app-background-color");
          }
        }
      }
    }
  }

  // A trailing unit/`%`/bare variable glued right after `#{...}` in a
  // selector is a real construct (a keyframe step generated by a loop,
  // `#{$i}%`), not a nil-cost corner: read it back at the AST level, not
  // just structurally.
  {
    const std::string text =
        "@keyframes fade {\n"
        "  #{$i}% { opacity: 1; }\n"
        "}\n"
        "#{$sel}$y { color: red; }\n";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "<keyframe interpolation>");

    const auto& sheet =
        *static_cast<const scss::ast::Stylesheet*>(result.value);
    auto firstSequence = [](const scss::ast::Ruleset* r)
        -> const scss::ast::SimpleSelectorSequence* {
      if (r == nullptr || r->selectors == nullptr ||
          r->selectors->selectors.size() != 1 ||
          r->selectors->selectors[0]->sequences.size() != 1)
        return nullptr;
      return r->selectors->selectors[0]->sequences[0];
    };

    const scss::ast::KeyframesDeclaration* kf = nullptr;
    const scss::ast::Ruleset* bare = nullptr;
    for (const scss::ast::Statement* stmt : sheet.statements) {
      if (is<scss::ast::KeyframesDeclaration>(stmt))
        kf = static_cast<const scss::ast::KeyframesDeclaration*>(stmt);
      else if (is<scss::ast::Ruleset>(stmt))
        bare = static_cast<const scss::ast::Ruleset*>(stmt);
    }

    const scss::ast::Ruleset* step =
        (kf != nullptr && kf->body != nullptr &&
         kf->body->statements.size() == 1 &&
         is<scss::ast::Ruleset>(kf->body->statements[0]))
            ? static_cast<const scss::ast::Ruleset*>(kf->body->statements[0])
            : nullptr;
    const scss::ast::SimpleSelectorSequence* stepSeq = firstSequence(step);
    CHECK(stepSeq != nullptr && stepSeq->items.size() == 1 &&
          is<scss::ast::Interpolation>(stepSeq->items[0]));
    if (stepSeq != nullptr && stepSeq->items.size() == 1 &&
        is<scss::ast::Interpolation>(stepSeq->items[0])) {
      CHECK(static_cast<const scss::ast::Interpolation*>(stepSeq->items[0])
                ->trailingUnit == "%");
    }

    const scss::ast::SimpleSelectorSequence* bareSeq = firstSequence(bare);
    CHECK(bareSeq != nullptr && bareSeq->items.size() == 2 &&
          is<scss::ast::Interpolation>(bareSeq->items[0]) &&
          is<scss::ast::VariableRef>(bareSeq->items[1]));
    if (bareSeq != nullptr && bareSeq->items.size() == 2 &&
        is<scss::ast::Interpolation>(bareSeq->items[0]) &&
        is<scss::ast::VariableRef>(bareSeq->items[1])) {
      CHECK(
          static_cast<const scss::ast::VariableRef*>(bareSeq->items[1])->name ==
          "y");
    }
  }

  // multiplicative > additive > relational > equality > and > or (Sass,
  // "Operators", order of operations): the first line is Sass's own
  // worked example, `1 + 2 * 3 == 1 + (2 * 3)`.
  {
    const std::string text =
        "$a: 1 + 2 * 3 == 1 + (2 * 3);\n"
        "$b: 1 < 2 and 3 == 4 or 5 > 6;\n";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "<precedence>");

    const auto& sheet =
        *static_cast<const scss::ast::Stylesheet*>(result.value);
    CHECK(sheet.statements.size() == 2);
    if (sheet.statements.size() == 2) {
      const auto* const a = static_cast<const scss::ast::VariableDeclaration*>(
          sheet.statements[0]);
      const auto* const eq =
          is<scss::ast::BinaryExpr>(a->value)
              ? static_cast<const scss::ast::BinaryExpr*>(a->value)
              : nullptr;
      const auto* const add =
          eq != nullptr && is<scss::ast::BinaryExpr>(eq->left)
              ? static_cast<const scss::ast::BinaryExpr*>(eq->left)
              : nullptr;
      const auto* const mul =
          add != nullptr && is<scss::ast::BinaryExpr>(add->right)
              ? static_cast<const scss::ast::BinaryExpr*>(add->right)
              : nullptr;
      CHECK(eq != nullptr && eq->op == scss::ast::Op::eq && add != nullptr &&
            add->op == scss::ast::Op::plus && mul != nullptr &&
            mul->op == scss::ast::Op::times);

      const auto* const b = static_cast<const scss::ast::VariableDeclaration*>(
          sheet.statements[1]);
      const auto* const orExpr =
          is<scss::ast::BinaryExpr>(b->value)
              ? static_cast<const scss::ast::BinaryExpr*>(b->value)
              : nullptr;
      const auto* const andExpr =
          orExpr != nullptr && is<scss::ast::BinaryExpr>(orExpr->left)
              ? static_cast<const scss::ast::BinaryExpr*>(orExpr->left)
              : nullptr;
      const auto* const lt =
          andExpr != nullptr && is<scss::ast::BinaryExpr>(andExpr->left)
              ? static_cast<const scss::ast::BinaryExpr*>(andExpr->left)
              : nullptr;
      CHECK(orExpr != nullptr && orExpr->op == scss::ast::Op::or_ &&
            andExpr != nullptr && andExpr->op == scss::ast::Op::and_ &&
            lt != nullptr && lt->op == scss::ast::Op::less);
    }
  }

  // dart-sass, `_expression` and `_parentheses`: after an item, `+` and a
  // `-` before a blank or a variable are operators, a `-` glued to a number
  // behind a blank opens the next item; `(x)` is a value in parens.
  {
    const std::string text =
        "$a: $b +$c;\n"
        "$d: $e - $f;\n"
        "$g: 1 -2;\n"
        "$h: ($i);\n";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "<signs>");

    const auto& sheet =
        *static_cast<const scss::ast::Stylesheet*>(result.value);
    const auto value = [&](std::size_t i) -> const scss::ast::ComponentValue* {
      return i < sheet.statements.size()
                 ? static_cast<const scss::ast::VariableDeclaration*>(
                       sheet.statements[i])
                       ->value
                 : nullptr;
    };
    const auto binary = [&](std::size_t i) -> const scss::ast::BinaryExpr* {
      return is<scss::ast::BinaryExpr>(value(i))
                 ? static_cast<const scss::ast::BinaryExpr*>(value(i))
                 : nullptr;
    };
    const auto* const sum = binary(0);
    const auto* const difference = binary(1);
    CHECK(sum != nullptr && sum->op == scss::ast::Op::plus &&
          difference != nullptr && difference->op == scss::ast::Op::minus);
    CHECK(is<scss::ast::ListValue>(value(2)) &&
          static_cast<const scss::ast::ListValue*>(value(2))->items.size() ==
              2);
    CHECK(is<scss::ast::ParenGroup>(value(3)));
  }

  // A name glued to its `:` before a block is a pseudo-class, so the
  // statement is a style rule; a blank after the `:` makes it a declaration
  // with nested properties.
  {
    const std::string text =
        ".x {\n"
        "  a:hover, b::before { color: red; }\n"
        "  font: bold { family: x; }\n"
        "}\n";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "<declaration or style rule>");

    const auto& sheet =
        *static_cast<const scss::ast::Stylesheet*>(result.value);
    const auto* const outer =
        sheet.statements.size() == 1 &&
                is<scss::ast::Ruleset>(sheet.statements[0])
            ? static_cast<const scss::ast::Ruleset*>(sheet.statements[0])
            : nullptr;
    const scss::ast::Block* const body =
        outer != nullptr ? outer->body : nullptr;
    CHECK(body != nullptr && body->statements.size() == 2);
    if (body != nullptr && body->statements.size() == 2) {
      const auto* const rule =
          is<scss::ast::Ruleset>(body->statements[0])
              ? static_cast<const scss::ast::Ruleset*>(body->statements[0])
              : nullptr;
      CHECK(rule != nullptr && rule->selectors != nullptr &&
            rule->selectors->selectors.size() == 2);

      const auto* const font =
          is<scss::ast::PropertyDeclaration>(body->statements[1])
              ? static_cast<const scss::ast::PropertyDeclaration*>(
                    body->statements[1])
              : nullptr;
      CHECK(font != nullptr && font->value.size() == 1 &&
            font->nestedBlock != nullptr);
    }
  }

  // A name glued from a run and interpolations is one declaration; `&`
  // glued to `-#{...}` is one compound selector; a stray `;` is an empty
  // statement.
  {
    const std::string text =
        ".x {\n"
        "  margin-#{$a}-#{$b}: 0;;\n"
        "  &-#{$i}:hover { color: red; }\n"
        "}\n";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "<interpolated names>");

    const auto& sheet =
        *static_cast<const scss::ast::Stylesheet*>(result.value);
    const auto* const outer =
        sheet.statements.size() == 1 &&
                is<scss::ast::Ruleset>(sheet.statements[0])
            ? static_cast<const scss::ast::Ruleset*>(sheet.statements[0])
            : nullptr;
    const scss::ast::Block* const body =
        outer != nullptr ? outer->body : nullptr;
    CHECK(body != nullptr && body->statements.size() == 2);
    if (body != nullptr && body->statements.size() == 2) {
      const auto* const margin =
          is<scss::ast::PropertyDeclaration>(body->statements[0])
              ? static_cast<const scss::ast::PropertyDeclaration*>(
                    body->statements[0])
              : nullptr;
      CHECK(margin != nullptr && margin->property == "margin-" &&
            margin->suffix.size() == 3 &&
            is<scss::ast::Interpolation>(margin->suffix[0]) &&
            is<scss::ast::IdentValue>(margin->suffix[1]) &&
            is<scss::ast::Interpolation>(margin->suffix[2]));

      const auto* const rule =
          is<scss::ast::Ruleset>(body->statements[1])
              ? static_cast<const scss::ast::Ruleset*>(body->statements[1])
              : nullptr;
      const scss::ast::SimpleSelectorSequence* const seq =
          rule != nullptr && rule->selectors != nullptr &&
                  rule->selectors->selectors.size() == 1 &&
                  rule->selectors->selectors[0]->sequences.size() == 1
              ? rule->selectors->selectors[0]->sequences[0]
              : nullptr;
      CHECK(seq != nullptr && seq->type != nullptr &&
            seq->type->hasParentRefPrefix && seq->items.size() == 2 &&
            is<scss::ast::Interpolation>(seq->items[0]) &&
            is<scss::ast::PseudoSelector>(seq->items[1]));
    }
  }

  // `@charset` builds nothing; `@import` takes a list; a parent suffix is any
  // identifier body; a `-` between interpolations stays in its compound.
  {
    const std::string text =
        "@charset \"UTF-8\";\n"
        "@import \"a\", \"b\";\n"
        ".x {\n"
        "  &--on { color: red; }\n"
        "  &-#{$a}-#{$b} { color: red; }\n"
        "}\n";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "<parent suffixes>");

    const auto& sheet =
        *static_cast<const scss::ast::Stylesheet*>(result.value);
    const auto* const imports =
        sheet.statements.size() == 2 &&
                is<scss::ast::ImportDeclaration>(sheet.statements[0])
            ? static_cast<const scss::ast::ImportDeclaration*>(
                  sheet.statements[0])
            : nullptr;
    CHECK(imports != nullptr && imports->morePaths.size() == 1);

    const auto* const outer =
        sheet.statements.size() == 2 &&
                is<scss::ast::Ruleset>(sheet.statements[1])
            ? static_cast<const scss::ast::Ruleset*>(sheet.statements[1])
            : nullptr;
    const scss::ast::Block* const body =
        outer != nullptr ? outer->body : nullptr;
    auto sequence =
        [&](unsigned i) -> const scss::ast::SimpleSelectorSequence* {
      if (body == nullptr || body->statements.size() != 2 ||
          !is<scss::ast::Ruleset>(body->statements[i]))
        return nullptr;
      const auto* const r =
          static_cast<const scss::ast::Ruleset*>(body->statements[i]);
      if (r->selectors == nullptr || r->selectors->selectors.size() != 1 ||
          r->selectors->selectors[0]->sequences.size() != 1)
        return nullptr;
      return r->selectors->selectors[0]->sequences[0];
    };
    const auto* const on = sequence(0);
    CHECK(on != nullptr && on->type != nullptr &&
          on->type->hasParentRefPrefix &&
          is<scss::ast::IdentValue>(on->type->name) &&
          static_cast<const scss::ast::IdentValue*>(on->type->name)->name ==
              "--on");
    const auto* const dashed = sequence(1);
    CHECK(dashed != nullptr && dashed->type != nullptr &&
          dashed->items.size() == 3 &&
          is<scss::ast::Interpolation>(dashed->items[0]) &&
          is<scss::ast::IdentValue>(dashed->items[1]) &&
          is<scss::ast::Interpolation>(dashed->items[2]));
  }

  // An unknown at-rule keeps its value as text, with or without a block;
  // `@at-root` and `@debug` have their own shapes; the last statement owes
  // no `;`.
  {
    const std::string text =
        "@page :first { margin: 1px; }\n"
        "@layer a, b;\n"
        ".x { @at-root .a { color: red; } @debug $a; }\n"
        "@import \"a\" screen;\n"
        "$v: \"x\"";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "<at-rules>");

    const auto& sheet =
        *static_cast<const scss::ast::Stylesheet*>(result.value);
    CHECK(sheet.statements.size() == 5);
    if (sheet.statements.size() == 5) {
      const auto* const page =
          is<scss::ast::AtStatementDeclaration>(sheet.statements[0])
              ? static_cast<const scss::ast::AtStatementDeclaration*>(
                    sheet.statements[0])
              : nullptr;
      CHECK(page != nullptr && page->name == "page" &&
            page->value.size() == 1 && is<scss::ast::RawText>(page->value[0]) &&
            static_cast<const scss::ast::RawText*>(page->value[0])->text ==
                ":first" &&
            page->body != nullptr);
      const auto* const layer =
          is<scss::ast::AtStatementDeclaration>(sheet.statements[1])
              ? static_cast<const scss::ast::AtStatementDeclaration*>(
                    sheet.statements[1])
              : nullptr;
      CHECK(layer != nullptr && layer->body == nullptr &&
            layer->value.size() == 1);
      const auto* const outer =
          is<scss::ast::Ruleset>(sheet.statements[2])
              ? static_cast<const scss::ast::Ruleset*>(sheet.statements[2])
              : nullptr;
      CHECK(outer != nullptr && outer->body != nullptr &&
            outer->body->statements.size() == 2 &&
            is<scss::ast::AtRootDeclaration>(outer->body->statements[0]) &&
            static_cast<const scss::ast::AtRootDeclaration*>(
                outer->body->statements[0])
                    ->rule != nullptr &&
            is<scss::ast::DebugDeclaration>(outer->body->statements[1]));
      const auto* const import =
          is<scss::ast::ImportDeclaration>(sheet.statements[3])
              ? static_cast<const scss::ast::ImportDeclaration*>(
                    sheet.statements[3])
              : nullptr;
      CHECK(import != nullptr && import->media.size() == 1);
      CHECK(is<scss::ast::VariableDeclaration>(sheet.statements[4]));
    }
  }

  // Any identifier glued to a number is its unit, an exponent is not; an
  // `@import`'s functions come before its media.
  {
    const std::string text =
        "$a: 1in;\n"
        "$b: 1e3;\n"
        "@import url(a.css) layer(base) screen;\n";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "<units>");

    const auto& sheet =
        *static_cast<const scss::ast::Stylesheet*>(result.value);
    const auto value = [&](unsigned i) -> const cursiv::AstNode* {
      return sheet.statements.size() == 3 &&
                     is<scss::ast::VariableDeclaration>(sheet.statements[i])
                 ? static_cast<const scss::ast::VariableDeclaration*>(
                       sheet.statements[i])
                       ->value
                 : nullptr;
    };
    CHECK(is<scss::ast::DimensionLit>(value(0)) &&
          static_cast<const scss::ast::DimensionLit*>(value(0))->text == "1in");
    CHECK(is<scss::ast::NumberLit>(value(1)) &&
          static_cast<const scss::ast::NumberLit*>(value(1))->magnitude ==
              1000);
    const auto* const import =
        sheet.statements.size() == 3 &&
                is<scss::ast::ImportDeclaration>(sheet.statements[2])
            ? static_cast<const scss::ast::ImportDeclaration*>(
                  sheet.statements[2])
            : nullptr;
    CHECK(import != nullptr && import->modifiers.size() == 1 &&
          import->media.size() == 1);
  }

  // `not` flags a media query and `and` joins its features; a class in a
  // pseudo-class argument keeps its glued interpolation.
  {
    const std::string text =
        "@media not all and (monochrome) {}\n"
        ":not(.a-#{$b}) {}\n";
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, "<media query>");

    const auto& sheet =
        *static_cast<const scss::ast::Stylesheet*>(result.value);
    const auto* const media =
        sheet.statements.size() == 2 &&
                is<scss::ast::MediaDeclaration>(sheet.statements[0])
            ? static_cast<const scss::ast::MediaDeclaration*>(
                  sheet.statements[0])
            : nullptr;
    const scss::ast::MediaQuery* const query =
        media != nullptr && media->queries.size() == 1 ? media->queries[0]
                                                       : nullptr;
    CHECK(query != nullptr && query->isNot &&
          is<scss::ast::IdentValue>(query->typeOrValue) &&
          static_cast<const scss::ast::IdentValue*>(query->typeOrValue)->name ==
              "all" &&
          query->expressions.size() == 1 &&
          is<scss::ast::MediaExpression>(query->expressions[0]) &&
          static_cast<const scss::ast::MediaExpression*>(query->expressions[0])
                  ->feature == "monochrome");

    const auto* const rule =
        sheet.statements.size() == 2 &&
                is<scss::ast::Ruleset>(sheet.statements[1])
            ? static_cast<const scss::ast::Ruleset*>(sheet.statements[1])
            : nullptr;
    const scss::ast::SimpleSelectorSequence* const seq =
        rule != nullptr && rule->selectors != nullptr &&
                rule->selectors->selectors.size() == 1 &&
                rule->selectors->selectors[0]->sequences.size() == 1
            ? rule->selectors->selectors[0]->sequences[0]
            : nullptr;
    const auto* const pseudo =
        seq != nullptr && seq->items.size() == 1 &&
                is<scss::ast::PseudoSelector>(seq->items[0])
            ? static_cast<const scss::ast::PseudoSelector*>(seq->items[0])
            : nullptr;
    CHECK(pseudo != nullptr && pseudo->args.size() == 1 &&
          is<scss::ast::ClassSelector>(pseudo->args[0]));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("scss_grammar_test");
}
