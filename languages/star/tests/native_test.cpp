#include <algorithm>
#include <cstdint>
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
#include "star/CoreServices.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<star::StarCoreServices,
                                               star::StarSharedCoreServices,
                                               star::install_core_module>();
  unsigned cif = 0, nmr = 0;
  for (const auto& c : nativeCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = cursiv::ast_cast<sa::Doc>(result.value);
    REQUIRE(doc);

    CHECK(result.cst().text() == source);
    syntax = c.star2 ? star::StringSyntax::star2 : star::StringSyntax::cif1;
    if (!c.cif.empty()) {
      ++cif;
      CHECK(doc_view(*doc) == cursiv::JsonValue::parse(c.cif));
    }
    if (!c.nmr.empty()) {
      ++nmr;
      CHECK(nmr_view(*doc) == cursiv::JsonValue::parse(c.nmr));
    }
    bool owned = !doc->parent, raw = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto inside = [&](std::string_view v) {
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
      if (auto* s = cursiv::ast_cast<sa::StringLit>(&n)) raw &= inside(s->raw);
      if (auto* s = cursiv::ast_cast<sa::Literal>(&n)) raw &= inside(s->text);
      if (auto* k = cursiv::ast_cast<sa::KeyVal>(&n)) raw &= inside(k->name);
      if (auto* b = cursiv::ast_cast<sa::DataBlock>(&n)) raw &= inside(b->name);
      if (auto* f = cursiv::ast_cast<sa::SaveFrame>(&n)) raw &= inside(f->name);
      if (auto* h = cursiv::ast_cast<sa::LoopHeader>(&n))
        for (auto& v : h->items)
          if (auto* s = std::get_if<std::string_view>(&v)) raw &= inside(*s);
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     result.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *doc);
    REQUIRE(owned);
    REQUIRE(raw);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    std::vector<std::string> codes;
    for (auto& d : validation.diagnostics) {
      REQUIRE(d.code);
      REQUIRE(d.code->isString());
      REQUIRE(d.range.begin < d.range.end);
      REQUIRE(d.range.end <= source.size());
      codes.push_back(d.code->string());
    }
    std::sort(codes.begin(), codes.end());
    std::string errors;
    for (const auto& s : codes) {
      if (!errors.empty()) errors += '|';
      errors += s;
    }
    CHECK(errors == c.errors);
    if (c.name == "header-explicit-stop") {
      auto* b = std::get<sa::DataBlock*>(doc->blocks[0]);
      auto* l = std::get<sa::Loop*>(b->elements[0]);
      REQUIRE(l->header->items.size() == 3);
      CHECK(std::get<std::string_view>(l->header->items[0]) == "_outer");
      CHECK(std::get<std::string_view>(l->header->items[2]) == "_after");
      REQUIRE(l->values.size() == 4);
      REQUIRE(cursiv::ast_cast<sa::Stop>(l->values.back()));
      auto* h = std::get<sa::LoopHeader*>(l->header->items[1]);
      REQUIRE(h->closed);
      REQUIRE(h->items.size() == 1);
      CHECK(std::get<std::string_view>(h->items[0]) == "_inner");
    }
    if (c.name == "global") {
      REQUIRE(doc->blocks.size() == 3);
      auto* g = std::get<sa::Global*>(doc->blocks[1]);
      REQUIRE(g->elements.size() == 1);
      CHECK(std::get<sa::KeyVal*>(g->elements[0])->name == "_b");
    }
    if (c.name == "original-example4") {
      auto* b = std::get<sa::DataBlock*>(doc->blocks[0]);
      auto* l = std::get<sa::Loop*>(b->elements[0]);
      unsigned stops = 0;
      for (auto* v : l->values)
        stops += cursiv::ast_cast<sa::Stop>(v) != nullptr;
      REQUIRE(l->header->items.size() == 3);
      REQUIRE(star::nested_header(*l->header));
      CHECK(stops == 3);
    }
  }

  CHECK(cif == 35 && nmr == 8);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("star_native_test");
}
