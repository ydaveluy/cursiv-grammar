#include <array>
#include <cstdint>
#include <string>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "iso8601/CoreServices.hpp"
#include "native_followup_cases.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<iso8601::Iso8601CoreServices,
                             iso8601::Iso8601SharedCoreServices,
                             iso8601::install_core_module>();
  iso8601_native_followup::run(language);
  unsigned equal = 0, policies = 0;
  for (const auto& c : nativeCases) {
    std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = cursiv::ast_cast<ia::Document>(result.value);
    REQUIRE(doc);

    CHECK(result.cst().text() == source);
    const auto view = normalize_separator(iso_view(*doc));
    if (!c.native.empty()) {
      if (!c.policy.empty()) {
        ++policies;
        REQUIRE(view != cursiv::JsonValue::parse(c.native));
        CHECK(view == cursiv::JsonValue::parse(c.policy));
      } else {
        ++equal;
        CHECK(view == cursiv::JsonValue::parse(c.native));
      }
    }
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    REQUIRE(validation.diagnostics.size() == (c.error.empty() ? 0u : 1u));
    REQUIRE(c.error.empty() ||
            (validation.diagnostics[0].code == c.error &&
             validation.diagnostics[0].range.begin <
                 validation.diagnostics[0].range.end &&
             validation.diagnostics[0].range.end <= source.size()));
    bool owned = doc->parent == nullptr, raw = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto inside = [&](std::string_view v) {
      auto lo = reinterpret_cast<std::uintptr_t>(source.data()),
           p = reinterpret_cast<std::uintptr_t>(v.data());
      return p >= lo && p - lo <= source.size() &&
             v.size() <= source.size() - (p - lo);
    };
    const auto fields = [&](const auto& values) {
      for (const auto& v : values)
        if (v) raw &= inside(*v);
    };
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      if (const auto* d = cursiv::ast_cast<ia::DateValue>(&n))
        fields(std::array{d->century, d->year, d->month, d->day, d->week,
                          d->weekDay, d->ordinalDay});
      if (const auto* t = cursiv::ast_cast<ia::TimeValue>(&n)) {
        raw &= inside(t->hour);
        fields(std::array{t->minute, t->second});
      }
      if (const auto* z = cursiv::ast_cast<ia::TimeZoneValue>(&n))
        fields(std::array{z->hour, z->minute});
      if (const auto* d = cursiv::ast_cast<ia::DurationParts>(&n))
        fields(std::array{d->years, d->months, d->weeks, d->days, d->hours,
                          d->minutes, d->seconds});
      if (const auto* r = cursiv::ast_cast<ia::Recurring>(&n); r && r->count)
        raw &= inside(*r->count);
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     result.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *doc);
    REQUIRE(owned);
    REQUIRE(seen.size() == result.nodes().size());
    REQUIRE(raw);
    if (c.name == "expanded-year") {
      const auto* d = std::get_if<ia::DateValue*>(&doc->value);
      REQUIRE(d);
      REQUIRE(*d);
      CHECK((*d)->year == "+123456789012345678901234");
    }
  }

  CHECK(equal == 53 && policies == 2);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("iso8601_native_test");
}
