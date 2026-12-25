#pragma once

#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"

namespace score_shape_cases {
inline void run(const auto& language) {
  struct Case {
    const char* id;
    const char* source;
    bool valid;
  };
  const Case cases[] = {
      {"voice", "[c]", true},
      {"empty-score", "{}", true},
      {"empty-voice", "[]", true},
      {"one-voice-score", "{[c]}", true},
      {"two-voices", "{[c], [d]}", true},
      {"voices-comments", "{[c] %voice\n, (*nested(*x*)*) [d]}", true},
      {"integer-variable", "$n=-12; [c]", true},
      {"real-variable", "$r=+.5; [c]", true},
      {"string-variable", "$s=\"text\"; []", true},
      {"tag-id", "[\\tag:007<dx=2hs> c]", true},
      {"bar-parameter", "[|<2> c]", true},
      {"bar-range", "[|(c)]", true},
      {"unit-prefix-name", "[\\tag<cmValue=2cm>]", true},
      {"unit-prefix-bare", "[\\tag<msValue,s1>]", true},
      {"unit-string", "[\\tag<\"cm\">]", true},
      {"missing-voice-comma", "{[c] [d]}", false},
      {"leading-voice-comma", "{,[c]}", false},
      {"trailing-voice-comma", "{[c],}", false},
      {"bare-voice-list", "[c],[d]", false},
      {"two-scores", "{[c]}{[d]}", false},
      {"two-single-voices", "[c][d]", false},
      {"bare-variable", "$x=bare; []", false},
      {"variable-variable", "$x=$y; []", false},
      {"unit-variable", "$x=2cm; []", false},
      {"named-variable", "$x=name=2; []", false},
      {"bar-id", "[|:1]", false},
      {"missing-value", "$x=; []", false},
      {"missing-score", "$x=1;", false},
      {"bare-m", "[\\tag<m>]", false},
      {"bare-cm", "[\\tag<cm>]", false},
      {"bare-mm", "[\\tag<mm>]", false},
      {"bare-in", "[\\tag<in>]", false},
      {"bare-pt", "[\\tag<pt>]", false},
      {"bare-pc", "[\\tag<pc>]", false},
      {"bare-hs", "[\\tag<hs>]", false},
      {"bare-rl", "[\\tag<rl>]", false},
      {"bare-ms", "[\\tag<ms>]", false},
      {"bare-s", "[\\tag<s>]", false},
      {"unit-name", "[\\tag<cm=2>]", false},
      {"milliseconds-name", "[\\tag<ms=2>]", false},
  };
  for (const auto& test : cases) {
    const auto v =
        cursiv::test::validationHelper(language.language, test.source);
    const auto& r = v.document->parseResult;
    if (!test.valid) {
      CHECK(!r.accepted || r.cst().recovered() || !v.diagnostics.empty());
      continue;
    }
    CHECK(r.accepted);
    CHECK(!r.cst().recovered());
    CHECK(v.diagnostics.empty());
    const auto* root = r.template valueAs<guido::ast::Prog>();
    CHECK(root);
    if (!root) continue;
    CHECK(root->parent == v.document.get());
    CHECK(root->segments.size() + root->sequences.size() == 1);
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto visit = [&](auto&& self, const cursiv::AstNode* node) {
      REQUIRE(node);
      REQUIRE(seen.insert(node).second);
      language.language.astReflection->visitProperties(
          *node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == node);
            CHECK(r.cst().contains(node->cstNodeId, child.cstNodeId));
            self(self, &child);
          });
    };
    visit(visit, root);
    CHECK(seen.size() == r.nodes().size());
  }
  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser, "$n=-12; $r=+.5; $s=\"text\"; {[c], [d]}");
  const auto* root = result.template valueAs<guido::ast::Prog>();
  REQUIRE(root);
  REQUIRE(root->variables.size() == 3);
  REQUIRE(root->segments.size() == 1);
  CHECK(root->segments[0]->sequences.size() == 2);
  CHECK(root->sequences.empty());
  const auto* n = root->variables[0]->value;
  const auto* real = root->variables[1]->value;
  const auto* text = root->variables[2]->value;
  REQUIRE(n);
  REQUIRE(real);
  REQUIRE(text);
  CHECK(n->text == "-12");
  CHECK(!n->real);
  CHECK(!n->quoted);
  CHECK(real->text == "+.5");
  CHECK(real->real);
  CHECK(!real->quoted);
  CHECK(text->text == "text");
  CHECK(text->quoted);
  CHECK(!text->real);
  CHECK(n->parent == root->variables[0]);
  CHECK(real->parent == root->variables[1]);
  CHECK(text->parent == root->variables[2]);
}
}  // namespace score_shape_cases
