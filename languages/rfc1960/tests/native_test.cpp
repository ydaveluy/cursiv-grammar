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
#include "rfc1960/CoreServices.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<rfc1960::Rfc1960CoreServices,
                             rfc1960::Rfc1960SharedCoreServices,
                             rfc1960::install_core_module>();
  unsigned native = 0;
  for (const auto& c : nativeCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* domain = cursiv::ast_cast<rfc1960::ast::Filter>(result.value);
    REQUIRE(domain);

    CHECK(result.cst().text() == source);
    if (!c.native.empty()) {
      ++native;
      CHECK(filter_view(domain) == cursiv::JsonValue::parse(c.native));
    }
    using namespace rfc1960::ast;
    if (const auto* simple = cursiv::ast_cast<Simple>(domain);
        simple && c.name != "leading-space") {
      const auto op = simple->op == CompareOp::equal              ? "="
                      : simple->op == CompareOp::approx           ? "~="
                      : simple->op == CompareOp::greater_or_equal ? ">="
                                                                  : "<=";
      CHECK(source == "(" + std::string(simple->attr) + op +
                          std::string(simple->value) + ")");
    }
    if (const auto* ext = cursiv::ast_cast<Extensible>(domain)) {
      std::string spelling = "(" + (ext->attr ? std::string(*ext->attr) : "");
      for (auto qualifier : ext->qualifiers)
        spelling += ":" + std::string(qualifier);
      spelling += ":=" + std::string(ext->value) + ")";
      CHECK(spelling == source);
    }
    if (const auto* sub = cursiv::ast_cast<Substring>(domain)) {
      std::string spelling = "(" + std::string(sub->attr) + "=";
      if (sub->initial) spelling += *sub->initial;
      spelling += '*';
      for (auto part : sub->middle) spelling += std::string(part) + "*";
      if (sub->final_) spelling += *sub->final_;
      spelling += ')';
      CHECK(spelling == source);
    }
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    REQUIRE(validation.diagnostics.size() == (c.error.empty() ? 0u : 1u));
    REQUIRE(c.error.empty() ||
            (validation.diagnostics[0].code == c.error &&
             validation.diagnostics[0].range.begin <
                 validation.diagnostics[0].range.end &&
             validation.diagnostics[0].range.end <= source.size()));
    bool owned = domain->parent == nullptr;
    std::unordered_set<const cursiv::AstNode*> seen;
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
    walk(walk, *domain);
    REQUIRE(owned);
    CHECK(seen.size() == result.nodes().size());
  }

  CHECK(native == 34);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("rfc1960_native_test");
}
