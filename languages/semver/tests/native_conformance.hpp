#pragma once
// Boundary cases frozen from python-semver 3.1.0 (2026-10-25).
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace native_conformance {
inline void run() {
  auto language = cursiv::createLanguage<semver::SemverCoreServices,
                                         semver::SemverSharedCoreServices,
                                         semver::install_core_module>();
  auto factory = semver::generated::Semver::createParser();

  for (std::string_view text :
       {"0.0.0", "123.456.789", "1.2.3-alpha", "1.2.3--", "1.2.3-0",
        "1.2.3-1.0.10", "1.2.3-01a", "1.2.3-x.000a", "1.2.3+a.001", "1.2.3+---",
        "1.2.3-alpha.0+build.001", "18446744073709551616.0.1",
        "9007199254740993.0.1"}) {
    auto r =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    auto f = factory->parse(text, cursiv::kNoCancel);
    const auto* v = r.valueAs<semver::ast::Semver>();
    const auto* w = f.valueAs<semver::ast::Semver>();
    CHECK(v && v->core);
    if (!v || !v->core) continue;
    auto spelling = [](const semver::ast::Semver& n) {
      std::string s(n.core->major);
      s += ".";
      s += n.core->minor;
      s += ".";
      s += n.core->patch;
      for (auto [prefix, seg] :
           {std::pair{'-', n.preRelease}, std::pair{'+', n.build}})
        if (seg) {
          s += prefix;
          for (std::size_t i = 0; i < seg->identifiers.size(); ++i) {
            if (i) s += '.';
            s += seg->identifiers[i];
          }
        }
      return s;
    };
    CHECK(spelling(*v) == text && r.cst().text() == text);
    CHECK(w && w->core && f.accepted && !f.cst().recovered() &&
          spelling(*w) == text);
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& n) -> void {
      CHECK(seen.insert(&n).second);
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& c) {
            CHECK(c.parent == &n && r.cst().contains(n.cstNodeId, c.cstNodeId));
            self(self, c);
          });
    };
    walk(walk, *v);
    CHECK(seen.size() == r.nodes().size());
    CHECK(cursiv::test::validationHelper(language.language, std::string(text))
              .diagnostics.empty());
  }
  for (std::string_view text :
       {"", "1", "1.2", "v1.2.3", " 1.2.3", "1.2.3\n", "1.2.3-", "1.2.3+",
        "1.2.3-a..b", "1.2.3-a_b", "1.2.3-å", "1.2.3-١"}) {
    const auto r = language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  const std::string_view invalid = "00.01.002-alpha.00.01";
  const auto validation =
      cursiv::test::validationHelper(language.language, std::string(invalid));
  const std::pair<std::size_t, std::size_t> spans[] = {
      {0, 2}, {3, 5}, {6, 9}, {16, 18}, {19, 21}};
  CHECK(validation.diagnostics.size() == 5);
  for (std::size_t i = 0; i < validation.diagnostics.size() && i < 5; ++i) {
    const auto& d = validation.diagnostics[i];
    CHECK(d.severity == cursiv::DiagnosticSeverity::Error &&
          d.range.begin == spans[i].first && d.range.end == spans[i].second &&
          d.code && d.code->isString() &&
          d.code->string() == (i < 3 ? "semver.core-leading-zero"
                                     : "semver.prerelease-leading-zero"));
  }
}
}  // namespace native_conformance
