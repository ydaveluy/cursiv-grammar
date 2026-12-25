#pragma once
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "javacc/UnicodeEscapeTranslator.hpp"
#include "javacc/ast.hpp"
namespace javacc_native_followup {
inline constexpr std::string_view kUri = "file:///P.jj";
template <class Language>
void unicode_input(const Language& language) {
  struct Case {
    std::string_view source, text;
    bool invalid = false;
  };
  // Expected UTF-16 units recorded from native JavaCC7 JavaCharStream,
  // represented as UTF-8 scalars, or preserved escapes for lone units.
  for (const auto& c :
       {Case{R"(\u0041)", "A"}, Case{R"(\uuuu0041)", "A"},
        Case{R"(\\u0041)", R"(\\u0041)"}, Case{R"(\\\u0041)", R"(\\A)"},
        Case{R"(\\\\u0041)", R"(\\\\u0041)"},
        Case{R"(\u005cu0041)", R"(\u0041)"}, Case{R"(\u005c\u0041)", R"(\A)"},
        Case{R"(\u005c\\u0041)", R"(\\\u0041)"}, Case{R"(\u000a)", "\n"},
        Case{R"(\uD835\uDC9C)", "𝒜"}, Case{R"(\uD800)", R"(\uD800)"},
        Case{R"(\uDC00)", R"(\uDC00)"}, Case{R"(\u12x4)", "", true},
        Case{R"(\u1)", "", true}, Case{R"(\u٠٠٤١)", "", true}}) {
    cursiv::SourceTranslation out(c.source);
    javacc::UnicodeEscapeTranslator{}.translate(kUri, c.source, out,
                                                cursiv::kNoCancel);
    out.finish();
    if (c.invalid) {
      CHECK(out.errors().size() == 1);
    } else {
      CHECK(out.errors().empty());
      CHECK(out.text() == c.text);
    }
    for (const auto& d : out.errors()) {
      REQUIRE(d.begin <= d.end);
      CHECK(d.end <= c.source.size());
    }
  }
  constexpr std::string_view source = R"jj(\u0050ARSER_BEGIN(P)
cl\u0061ss P { int \u0078=1; }
PARSER_END(P)
// comment\u000avoid S():{}{<EOF>}
)jj";
  const auto result = cursiv::parseDocumentText(language.language, kUri, source,
                                                cursiv::kNoCancel);
  REQUIRE(result.accepted);
  REQUIRE(!result.cst().recovered());
  CHECK(result.diagnostics.empty());
  REQUIRE(result.value);
  CHECK(result.cst().text() == source);
  REQUIRE(result.cst().grammar() != nullptr);
  bool name = false;
  for (const auto* node : result.nodes()) {
    if (const auto* p =
            cursiv::ast_cast<javacc::ast::VariableDeclaratorId>(node))
      name |=
          p->name == "x" && result.cst().text(p->cstNodeId).find(R"(\u0078)") !=
                                std::string_view::npos;
  }
  REQUIRE(name);
  std::unordered_set<const cursiv::AstNode*> seen;
  bool owned = true;
  auto walk = [&](auto&& self, const cursiv::AstNode& node) {
    if (!seen.insert(&node).second) {
      owned = false;
      return;
    }
    language.language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          owned &= child.parent == &node &&
                   result.cst().contains(node.cstNodeId, child.cstNodeId);
          self(self, child);
        });
  };
  walk(walk, *result.value);
  REQUIRE(owned);
  REQUIRE(seen.size() == result.nodes().size());
  for (cursiv::NodeId id = 0; id < result.cst().size(); ++id) {
    const auto& n = result.cst()[id];
    REQUIRE(n.begin <= n.end);
    REQUIRE(n.end <= source.size());
    CHECK(!id || n.end >= result.cst()[id - 1].end);
  }
  const auto malformed = cursiv::parseDocumentText(
      language.language, kUri,
      R"(\u12x4PARSER_BEGIN(P) class P{} PARSER_END(P) void S():{}{<EOF>})",
      cursiv::kNoCancel);

  bool error = false;
  for (const auto& d : malformed.diagnostics)
    error |= d.message == "Malformed JavaCC Unicode escape" && d.begin == 0 &&
             d.end == 5;
  CHECK(error);
}
}  // namespace javacc_native_followup
