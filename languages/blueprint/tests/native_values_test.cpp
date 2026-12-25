#include <algorithm>
#include <string>
#include <string_view>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "blueprint/CoreServices.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
namespace a = blueprint::ast;

namespace {

void the_examples_parse() {
  const auto lang =
      cursiv::createLanguage<blueprint::BlueprintCoreServices,
                             blueprint::BlueprintSharedCoreServices,
                             blueprint::install_core_module>();

  for (const auto& c : cases) {
    const std::string_view id = c.name, text = c.source;
    auto r = cursiv::test::expectCleanParse(*lang.language.parser, text);

    CHECK(r.cst().text() == text);
    auto* d = cursiv::ast_cast<a::Document>(r.value);
    CHECK(d);
    if (!d) continue;
    if (c.expected)
      CHECK(audit::view(*d) == cursiv::JsonValue::parse(c.expected));
    CHECK(d->bom == (id == "bom"));
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      if (auto* s = cursiv::ast_cast<a::StringLit>(&n))
        CHECK(s->raw.size() >= 2 && text.find(s->raw) != text.npos);
      lang.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     r.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *d);
    CHECK(owned && seen.size() == r.nodes().size());
    a::Assignment* assign = nullptr;
    a::Module* module = nullptr;
    if (!d->definitions.empty()) {
      if (auto* x = std::get_if<a::Assignment*>(&d->definitions[0]))
        assign = *x;
      if (auto* x = std::get_if<a::Module*>(&d->definitions[0])) module = *x;
    }
    if (id.starts_with("int-") && assign && assign->value &&
        assign->value->terms.size() == 1) {
      auto* n = std::get_if<a::IntegerLit*>(&assign->value->terms[0]);
      CHECK(n && *n &&
            (*n)->raw == (id == "int-spaced-minus" ? "-123" : text.substr(2)));
    }
    if ((id.starts_with("string-") || id == "raw-string" ||
         id == "raw-string-lines") &&
        assign && assign->value && assign->value->terms.size() == 1) {
      auto* n = std::get_if<a::StringLit*>(&assign->value->terms[0]);
      CHECK(n && *n && (*n)->raw == text.substr(2));
      if (n && *n && id == "string-nul")
        CHECK(blueprint::string_value(**n).text == std::string(3, '\0'));
      if (n && *n && id == "raw-string-lines")
        CHECK(blueprint::string_value(**n).text == "a\nbc");
    }
    if (id == "module-legacy" || id == "module-legacy-bad-separator") {
      CHECK(module && module->parenthesized && !module->properties.empty() &&
            module->properties[0]->equals == (id == "module-legacy"));
    }
    if (id == "module-brace-bad-separator") {
      CHECK(module && !module->parenthesized &&
            module->properties.size() == 1 && module->properties[0]->equals);
    }
    if (id == "append-spaced") {
      auto* n = d->definitions.size() == 2
                    ? std::get_if<a::Assignment*>(&d->definitions[1])
                    : nullptr;
      CHECK(n && *n && (*n)->append);
    }
    if (id == "select-tuple" && assign && assign->value) {
      auto* n = std::get_if<a::Select*>(&assign->value->terms[0]);
      CHECK(n && *n && (*n)->tuple && (*n)->conditions.size() == 2 &&
            (*n)->cases.size() == 2 && (*n)->cases[0]->tuple &&
            (*n)->cases[0]->patterns.size() == 2 && (*n)->cases[1]->comma);
    }
    auto v = cursiv::test::validationHelper(lang.language, std::string(text));
    std::vector<std::string> codes;
    for (const auto& x : v.diagnostics) {
      CHECK(x.code && x.code->isString() && x.range.begin < x.range.end &&
            x.range.end <= text.size());
      if (x.code && x.code->isString()) codes.push_back(x.code->string());
    }
    std::sort(codes.begin(), codes.end());
    std::string actual;
    for (auto& x : codes) {
      if (!actual.empty()) actual += ",";
      actual += x;
    }
    CHECK(actual == c.errors);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("blueprint_native_values_test");
}
