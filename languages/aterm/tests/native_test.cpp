#include <cstdint>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "aterm/CoreServices.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<aterm::AtermCoreServices,
                                               aterm::AtermSharedCoreServices,
                                               aterm::install_core_module>();
  unsigned equal = 0, policies = 0, limitations = 0, negative = 0;
  for (const auto& c : nativeCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    const auto* d = cursiv::ast_cast<aterm::ast::Doc>(r.value);
    const bool clean =
        r.accepted && !r.cst().recovered() && r.diagnostics.empty();
    CHECK(r.cst().text() == source);
    CHECK(clean == c.clean);
    REQUIRE(d);
    bool raw = true, owned = !d->parent;
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto inside = [&](std::string_view v) {
      if (v.empty()) return true;
      auto lo = reinterpret_cast<std::uintptr_t>(source.data()),
           p = reinterpret_cast<std::uintptr_t>(v.data());
      return p >= lo && p - lo <= source.size() &&
             v.size() <= source.size() - (p - lo);
    };
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      if (auto* f = cursiv::ast_cast<aterm::ast::Function>(&n))
        raw &= inside(f->afun);
      if (auto* v = cursiv::ast_cast<aterm::ast::Number>(&n))
        raw &= inside(v->raw);
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     r.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *d);
    REQUIRE(raw);
    REQUIRE(owned);
    REQUIRE(seen.size() == r.nodes().size());
    if (!clean) {
      if (!c.native.empty())
        ++limitations;
      else
        ++negative;
      REQUIRE(!r.diagnostics.empty());
      continue;
    }
    const auto actual = view(d->term, r.cst());
    if (!c.rawPolicy.empty()) {
      ++policies;
      const auto* n = cursiv::ast_cast<aterm::ast::Number>(d->term);
      REQUIRE(n);
      CHECK(n->raw == c.rawPolicy);
      REQUIRE(actual != cursiv::JsonValue::parse(c.native));
    } else if (!c.native.empty()) {
      ++equal;
      CHECK(actual == cursiv::JsonValue::parse(c.native));
    }
    const auto v = cursiv::test::validationHelper(language.language, source);
    REQUIRE(v.diagnostics.size() == (c.error.empty() ? 0u : 1u));
    if (!c.error.empty()) {
      const auto& x = v.diagnostics[0];
      CHECK(x.code == c.error);
      REQUIRE(x.range.begin < x.range.end);
      REQUIRE(x.range.end <= source.size());
    }
  }

  CHECK(equal == 43 && policies == 5 && limitations == 1 && negative == 5);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("aterm_native_test");
}
