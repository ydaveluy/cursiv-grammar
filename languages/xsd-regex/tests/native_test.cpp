#include <cstdint>
#include <iterator>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "xsdregex/CoreServices.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<xsdregex::XsdRegexCoreServices,
                             xsdregex::XsdRegexSharedCoreServices,
                             xsdregex::install_core_module>();
  unsigned roundtrips = 0, controls = 0;
  for (const auto& c : nativeCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    const auto* d = cursiv::ast_cast<xa::RegExp>(r.value);
    const bool clean =
        r.accepted && !r.cst().recovered() && r.diagnostics.empty();
    REQUIRE(d);
    CHECK(r.cst().text() == source);
    CHECK(clean == c.clean);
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
      if (auto* p = cursiv::ast_cast<xa::CharProp>(&n)) raw &= inside(p->name);
      if (auto* q = cursiv::ast_cast<xa::Quantifier>(&n)) {
        raw &= inside(q->min);
        if (q->max) raw &= inside(*q->max);
      }
      if (auto* v = cursiv::ast_cast<xa::CharRange>(&n))
        raw &= inside(v->from) && inside(v->to);
      if (auto* p = cursiv::ast_cast<xa::Piece>(&n))
        if (auto* s = std::get_if<std::string_view>(&p->atom))
          raw &= inside(*s);
      if (auto* p = cursiv::ast_cast<xa::CharClassExpr>(&n))
        for (auto& v : p->items)
          if (auto* s = std::get_if<std::string_view>(&v)) raw &= inside(*s);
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
      REQUIRE(!r.diagnostics.empty());
      continue;
    }
    ++roundtrips;
    CHECK(pattern(*d) == source);
    const auto v = cursiv::test::validationHelper(language.language, source);
    REQUIRE(v.diagnostics.size() == (c.error.empty() ? 0u : 1u));
    if (!c.error.empty()) {
      ++controls;
      const auto& x = v.diagnostics[0];
      CHECK(x.code == c.error);
      REQUIRE(x.range.begin < x.range.end);
      REQUIRE(x.range.end <= source.size());
    }
    const auto first = [&]() { return d->branches[0]->pieces[0]; };
    if (c.name == "empty") {
      REQUIRE(d->branches.size() == 1);
      CHECK(d->branches[0]->pieces.empty());
    }
    if (c.name == "empty-alternatives") {
      REQUIRE(d->branches.size() == 3);
      CHECK(d->branches[0]->pieces.empty());
      REQUIRE(d->branches[1]->pieces.size() == 1);
      CHECK(d->branches[2]->pieces.empty());
    }
    if (c.name == "surrogate-property" || c.name == "complement-property") {
      auto* p = std::get<xa::CharProp*>(first()->atom);
      CHECK(p->name == "Cs");
      CHECK(p->negated == (c.name == "complement-property"));
    }
    if (c.name == "original-example-chargroup-sub1") {
      auto* p = std::get<xa::CharClassExpr*>(first()->atom);
      REQUIRE(p->items.size() == 2);
      CHECK(std::get<std::string_view>(p->items[0]) == "a");
      CHECK(std::get<std::string_view>(p->items[1]) == "-");
      REQUIRE(p->subtract);
      REQUIRE(p->subtract->items.size() == 1);
    }
    if (c.name == "original-example-chargroup-sub2") {
      auto* p = std::get<xa::CharClassExpr*>(first()->atom);
      REQUIRE(p->items.size() == 1);
      CHECK(std::get<std::string_view>(p->items[0]) == "-");
      REQUIRE(p->subtract);
    }
    if (c.name == "dash-internal") {
      auto* p = std::get<xa::CharClassExpr*>(first()->atom);
      REQUIRE(p->items.size() == 3);
      REQUIRE(std::holds_alternative<xa::CharRange*>(p->items[0]));
      CHECK(std::get<std::string_view>(p->items[1]) == "-");
      CHECK(std::get<std::string_view>(p->items[2]) == "c");
    }
    if (c.name == "range-escaped" || c.name == "range-escaped-reversed") {
      auto* p = std::get<xa::CharClassExpr*>(first()->atom);
      REQUIRE(p->items.size() == 1);
      auto* v = std::get<xa::CharRange*>(p->items[0]);
      CHECK(v->from == (c.name == "range-escaped" ? "\\t" : "\\n"));
      CHECK(v->to == (c.name == "range-escaped" ? "\\n" : "\\t"));
    }
    if (c.name == "quant-leading-zero") {
      auto* q = first()->quant;
      REQUIRE(q);
      CHECK(q->kind == xa::QuantifierKind::counted);
      CHECK(q->min == "0002");
      CHECK(q->max == "0003");
      REQUIRE(q->comma);
    }
    if (c.name == "quant-uint32-overflow") {
      auto* q = first()->quant;
      REQUIRE(q);
      CHECK(q->min == "4294967296");
      REQUIRE(!q->comma);
      REQUIRE(!q->max);
    }
    if (c.name == "quant-unbounded-text") {
      auto* q = first()->quant;
      REQUIRE(q);
      CHECK(q->min == "1234567890123456789012345678901234567890");
      REQUIRE(q->comma);
      REQUIRE(!q->max);
    }
    if (c.name == "original-non-ascii-chars") {
      const std::string_view expected[] = {"c", "a", "f", "é", "中", "\n"};
      REQUIRE(d->branches[0]->pieces.size() == std::size(expected));
      for (std::size_t i = 0; i < std::size(expected); ++i)
        CHECK(std::get<std::string_view>(d->branches[0]->pieces[i]->atom) ==
              expected[i]);
    }
  }

  CHECK(roundtrips == 47 && controls == 13);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("xsdregex_native_test");
}
