// The smoke test of the language: every corpus document parses clean, and
// two of them are read back field by field to catch a converter that
// silently mismaps its value (a color, a media query's structure).

#include <deque>
#include <string>

#include "audit_regressions.hpp"
#include "css3/CoreServices.hpp"
#include "css3/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "important_cases.hpp"

namespace {

const char* const kExamples[] = {
    "at-rule.css",          "bootstrap.css",
    "bootstrap-theme.css",  "bootstrap-theme.min.css",
    "example1.css",         "example2.css",
    "jquery-ui.css",        "jquery-ui.min.css",
    "mdn-at-charset.css",   "mdn-at-counter-style.css",
    "mdn-at-font-face.css", "mdn-at-font-feature-values.css",
    "mdn-at-import.css",    "mdn-at-keyframes.css",
    "mdn-at-media.css",     "mdn-at-namespace.css",
    "mdn-at-page.css",      "mdn-at-supports.css",
    "mdn-at-viewport.css",
};

void the_examples_parse() {
  const auto language = cursiv::createLanguage<css3::Css3CoreServices,
                                               css3::Css3SharedCoreServices,
                                               css3::install_core_module>();
  css3_audit::run(*language.language.parser);
  css3_important_cases::run(language.language);

  const auto dimensions = cursiv::test::expectCleanParse(
      *language.language.parser, "a{b:a 1px;c:calc(100% - 2.4em)}");
  unsigned known = 0;
  for (const auto* node : dimensions.nodes())
    if (cursiv::ast_cast<css3::ast::DimensionLit>(node)) ++known;

  CHECK(known == 2);

  // Regression: inspect the semantic payload, not only clean acceptance.
  {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser,
                                       "a { font: 16px/1.5 Arial, sans-serif; "
                                       "x: f(1,2/3); y: 1e2px; \\66 oo: 0; }");

    std::size_t commas = 0, slashes = 0;
    bool escapedName = false, exponent = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<css3::ast::PunctValue>(node)) {
        commas += value->text == ",";
        slashes += value->text == "/";
      }
      if (const auto* decl = cursiv::ast_cast<css3::ast::Declaration>(node))
        escapedName |= decl->property == "\\66 oo";
      if (const auto* value = cursiv::ast_cast<css3::ast::DimensionLit>(node))
        exponent |= value->text == "1e2px";
    }
    CHECK(commas == 2);
    CHECK(slashes == 2);
    REQUIRE(escapedName);
    CHECK(exponent);
  }

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<css3::ast::Stylesheet>();
    CHECK(root != nullptr);
  }

  // example1.css: three rulesets, bare element selectors, hex colors.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_EXAMPLE_DIR) + "/example1.css");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& sheet =
        *static_cast<const css3::ast::Stylesheet*>(result.value);
    REQUIRE(sheet.statements.size() == 3);

    REQUIRE(sheet.statements[0]->type ==
            &cursiv::kAstTypeTag<css3::ast::Ruleset>);
    const auto& body =
        *static_cast<const css3::ast::Ruleset*>(sheet.statements[0]);
    REQUIRE(body.selectors != nullptr);
    REQUIRE(body.selectors->selectors.size() == 1);
    REQUIRE(body.selectors->selectors[0]->sequences.size() == 1);
    const auto& bodySeq = *body.selectors->selectors[0]->sequences[0];
    REQUIRE(bodySeq.type != nullptr);
    CHECK(bodySeq.type->name == "body");
    REQUIRE(body.declarations.size() == 1);
    CHECK(body.declarations[0]->property == "color");
    REQUIRE(body.declarations[0]->value.size() == 1);
    REQUIRE(body.declarations[0]->value[0]->type ==
            &cursiv::kAstTypeTag<css3::ast::HashRef>);
    const auto& color0 =
        *static_cast<const css3::ast::HashRef*>(body.declarations[0]->value[0]);
    CHECK(color0.text == "#000000");
  }

  // mdn-at-media.css: the fourth @media combines only/type/three `and`
  // expressions.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_EXAMPLE_DIR) + "/mdn-at-media.css");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& sheet =
        *static_cast<const css3::ast::Stylesheet*>(result.value);
    REQUIRE(sheet.statements.size() == 4);
    REQUIRE(sheet.statements[3]->type ==
            &cursiv::kAstTypeTag<css3::ast::AtMedia>);
    const auto& media =
        *static_cast<const css3::ast::AtMedia*>(sheet.statements[3]);
    REQUIRE(media.queries != nullptr);
    REQUIRE(media.queries->queries.size() == 1);
    const auto& query = *media.queries->queries[0];
    REQUIRE(query.isOnly);
    CHECK(query.mediaType == "screen");
    REQUIRE(query.expressions.size() == 3);
    CHECK(query.expressions[0]->feature == "min-device-width");
    REQUIRE(media.body.size() == 1);
    CHECK(media.body[0]->type == &cursiv::kAstTypeTag<css3::ast::Ruleset>);
  }

  // calc()'s `*`/`/` bind tighter than `+`/`-`, and operators of equal
  // precedence associate left to right (CSS Values and Units Module Level
  // 3, section 8.1): `1px + 2px * 3` folds the product into one sum term,
  // and `10px - 3px - 2px` keeps three terms at one flat sum level.
  {
    // A node lives as long as its parse result, so each one is kept for the
    // checks below.
    std::deque<cursiv::ParseResult> results;
    auto calc_sum = [&](const char* text) -> const css3::ast::CalcSum* {
      const cursiv::ParseResult& result =
          results.emplace_back(cursiv::test::expectCleanParse(
              *language.language.parser, text, text));
      if (result.value == nullptr) return nullptr;
      const auto& sheet =
          *static_cast<const css3::ast::Stylesheet*>(result.value);
      if (sheet.statements.empty() ||
          sheet.statements[0]->type != &cursiv::kAstTypeTag<css3::ast::Ruleset>)
        return nullptr;
      const auto& rule =
          *static_cast<const css3::ast::Ruleset*>(sheet.statements[0]);
      if (rule.declarations.empty() || rule.declarations[0]->value.empty())
        return nullptr;
      const cursiv::AstNode* const value = rule.declarations[0]->value[0];
      if (value->type != &cursiv::kAstTypeTag<css3::ast::CalcExpr>)
        return nullptr;
      return static_cast<const css3::ast::CalcExpr*>(value)->sum;
    };

    const css3::ast::CalcSum* const sum1 =
        calc_sum("a { width: calc(1px + 2px * 3); }");
    REQUIRE(sum1 != nullptr);
    REQUIRE(sum1->terms.size() == 2);
    REQUIRE(sum1->ops.size() == 1);
    CHECK(sum1->ops[0] == css3::ast::CalcOp::add);
    REQUIRE(sum1->terms[0]->factors.size() == 1);
    REQUIRE(sum1->terms[1]->factors.size() == 2);
    REQUIRE(sum1->terms[1]->ops.size() == 1);
    CHECK(sum1->terms[1]->ops[0] == css3::ast::CalcOp::multiply);

    const css3::ast::CalcSum* const sum2 =
        calc_sum("a { width: calc(10px - 3px - 2px); }");
    REQUIRE(sum2 != nullptr);
    REQUIRE(sum2->terms.size() == 3);
    REQUIRE(sum2->ops.size() == 2);
    CHECK(sum2->ops[0] == css3::ast::CalcOp::subtract);
    CHECK(sum2->ops[1] == css3::ast::CalcOp::subtract);
  }

  // A prelude built only from what `simpleSelectorSequence` can never open
  // with builds `UnknownRuleset`; every real selector shape, including a
  // pseudo-class/element anywhere in it, builds `Ruleset` with a `Selector`
  // -- the two readings can both complete over one span (`a::before`, read
  // as a compound pseudo-element OR as flat ident/colon/colon/ident items),
  // so this is checked by AST type, not merely by a clean parse.
  {
    struct Case {
      const char* text;
      bool wantRuleset;
    };
    const Case cases[] = {
        {"a::before { color: red; }", true},
        {"p::first-line { color: red; }", true},
        {"li::marker { color: red; }", true},
        {".x:hover { color: red; }", true},
        {"div p:first-child { color: red; }", true},
        {"a:hover, a:focus { color: red; }", true},
        {":root { --x: 1; }", true},
        {"::selection { color: red; }", true},
        {"a:not(.b) { color: red; }", true},
        {"{ color: red; }", false},
        {"2 { color: red; }", false},
        {"\"x\" { color: red; }", false},
        {"foo() { color: red; }", false},
        {": { color: red; }", false},
    };
    for (const Case& c : cases) {
      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, c.text, c.text);

      const auto* const root = result.valueAs<css3::ast::Stylesheet>();
      REQUIRE(root != nullptr);
      const auto& sheet = *root;
      REQUIRE(sheet.statements.size() == 1);
      const bool isRuleset =
          sheet.statements[0]->type == &cursiv::kAstTypeTag<css3::ast::Ruleset>;
      const bool isUnknown = sheet.statements[0]->type ==
                             &cursiv::kAstTypeTag<css3::ast::UnknownRuleset>;
      REQUIRE(!c.wantRuleset || isRuleset);
      CHECK(c.wantRuleset || isUnknown);
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("css3_grammar_test");
}
