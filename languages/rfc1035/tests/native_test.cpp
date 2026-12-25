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
#include "rfc1035/CoreServices.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<rfc1035::Rfc1035CoreServices,
                             rfc1035::Rfc1035SharedCoreServices,
                             rfc1035::install_core_module>();
  for (const bool absolute : {false, true}) {
    const std::string prefix = std::string(63, 'a') + "." +
                               std::string(63, 'b') + "." +
                               std::string(63, 'c') + ".";
    for (const std::size_t finalSize : {61u, 62u}) {
      const std::string source =
          prefix + std::string(finalSize, 'd') + (absolute ? "." : "");
      cursiv::test::expectCleanParse(*language.language.parser, source);
      const auto validation =
          cursiv::test::validationHelper(language.language, source);

      REQUIRE(validation.diagnostics.size() == (finalSize == 62 ? 1u : 0u));
      CHECK(finalSize != 62 ||
            validation.diagnostics[0].code == "rfc1035.name-length");
    }
  }
  unsigned native = 0;
  for (const auto& c : nativeCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* domain = cursiv::ast_cast<rfc1035::ast::Domain>(result.value);
    REQUIRE(domain);

    CHECK(result.cst().text() == source);
    std::string spelling;
    for (std::size_t i = 0; i < domain->labels.size(); ++i) {
      if (i) spelling += '.';
      spelling += domain->labels[i];
    }
    CHECK(spelling == source);
    if (!c.native.empty()) {
      ++native;
      CHECK(native_view(*domain) == cursiv::JsonValue::parse(c.native));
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

  CHECK(native == 20);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("rfc1035_native_test");
}
