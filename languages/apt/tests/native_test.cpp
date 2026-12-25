#include <map>
#include <string>
#include <unordered_set>

#include "NativeCases.hpp"
#include "apt/CoreServices.hpp"
#include "apt/Word.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<apt::AptCoreServices, apt::AptSharedCoreServices,
                             apt::install_core_module>();
  for (const auto& c : nativeCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = result.valueAs<apt::ast::Document>();
    REQUIRE(doc);

    CHECK(result.cst().text() == source);
    REQUIRE(doc->records.size() == 1);
    const auto* record = doc->records[0];
    CHECK(record->uri == c.uri);
    CHECK(record->distribution == c.suite);
    REQUIRE(!record->commented);
    CHECK((record->type == apt::ast::Type::Deb ? "deb" : "deb-src") == c.type);
    REQUIRE(record->components.size() == c.components.size());
    REQUIRE(record->options.size() == c.options.size());
    for (std::size_t i = 0; i < c.components.size(); ++i)
      CHECK(record->components[i] == c.components[i]);
    for (std::size_t i = 0; i < c.options.size(); ++i) {
      CHECK(record->options[i]->name == c.options[i].first);
      CHECK(record->options[i]->value == c.options[i].second);
    }
    if (c.native) {
      CHECK(apt::word_value(record->distribution) == c.nativeSuite);
      for (std::size_t i = 0; i < c.nativeComponents.size(); ++i)
        CHECK(apt::word_value(record->components[i]) == c.nativeComponents[i]);
      std::map<std::string, std::string> options, expected;
      for (const auto* o : record->options)
        options[apt::word_value(o->name)] = apt::word_value(o->value);
      for (const auto& [key, value] : c.nativeOptions)
        expected[std::string(key)] = value;
      CHECK(options == expected);
    }
    bool owned = doc->parent == nullptr;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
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
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    REQUIRE(validation.diagnostics.size() == (c.error.empty() ? 0u : 1u));
    CHECK(c.error.empty() ||
          (validation.diagnostics[0].code == c.error &&
           validation.diagnostics[0].range.begin == c.errorBegin));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("apt_native_test");
}
