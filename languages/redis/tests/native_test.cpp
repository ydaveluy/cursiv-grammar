#include <algorithm>
#include <cstdint>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "redis/CoreServices.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<redis::RedisCoreServices,
                                               redis::RedisSharedCoreServices,
                                               redis::install_core_module>();
  unsigned equal = 0, negative = 0;
  for (const auto& c : nativeCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    const auto* d = cursiv::ast_cast<redis::ast::Document>(r.value);
    const bool clean =
        r.accepted && !r.cst().recovered() && r.diagnostics.empty();
    CHECK(r.cst().text() == source);
    CHECK(clean == c.clean);
    if (!clean) {
      ++negative;
      continue;
    }
    REQUIRE(d);
    if (!c.native.empty()) {
      ++equal;
      CHECK(view(*d, r.cst()) == cursiv::JsonValue::parse(c.native));
    }
    bool raw = true, owned = !d->parent;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      if (auto* a = cursiv::ast_cast<redis::ast::Argument>(&n)) {
        auto lo = reinterpret_cast<std::uintptr_t>(source.data()),
             p = reinterpret_cast<std::uintptr_t>(a->raw.data());
        raw &= p >= lo && p - lo <= source.size() &&
               a->raw.size() <= source.size() - (p - lo);
      }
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
    const auto v = cursiv::test::validationHelper(language.language, source);
    std::vector<std::string> codes;
    for (const auto& x : v.diagnostics) {
      REQUIRE(x.code);
      REQUIRE(x.code->isString());
      REQUIRE(x.range.begin < x.range.end);
      REQUIRE(x.range.end <= source.size());
      codes.push_back(x.code->string());
    }
    std::sort(codes.begin(), codes.end());
    std::string actual;
    for (auto& s : codes) {
      if (!actual.empty()) actual += '|';
      actual += s;
    }
    CHECK(actual == c.errors);
  }

  CHECK(equal == 97 && negative == 1);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("redis_native_test");
}
