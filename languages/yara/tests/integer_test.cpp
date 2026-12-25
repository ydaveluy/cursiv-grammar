#include <unordered_set>

#include "IntegerView.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "integer_cases.hpp"
#include "yara/CoreServices.hpp"
#include "yara/generated/Yara/Module.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<yara::YaraCoreServices,
                                               yara::YaraSharedCoreServices,
                                               yara::install_core_module>();
  const auto factory = yara::generated::Yara::createParser();
  for (const auto& c : cases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/numbers/" + c.file);

    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    CHECK(r.cst().text() == source);
    J::Array numbers;
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      const auto first = numbers.size();
      append_numbers(n, numbers);
      for (auto i = first; i < numbers.size(); ++i) {
        const auto& raw = numbers[i].object().at("raw").string();
        if (source.find(raw) == source.npos) owned = false;
      }
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     r.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *r.value);
    REQUIRE(owned);
    REQUIRE(seen.size() == r.nodes().size());
    REQUIRE(numbers.size() == c.raw.size());
    for (std::size_t i = 0; i < numbers.size(); ++i) {
      CHECK(numbers[i].object().at("raw").string() == c.raw[i]);
      CHECK(numbers[i].object().at("value").string() == c.value[i]);
    }
    const auto v = cursiv::test::validationHelper(language.language, source);
    bool found = c.code.empty() && v.diagnostics.empty();
    for (const auto& d : v.diagnostics) {
      if (d.code && d.code->isString() && d.code->string() == c.code) {
        found = true;
        const auto text = std::string_view(source).substr(
            d.range.begin, d.range.end - d.range.begin);
        bool precise = false;
        for (auto raw : c.raw) precise |= text == raw;
        REQUIRE(precise);
      }
    }
    REQUIRE(found);
    const auto second = cursiv::test::expectCleanParse(*factory, source);

    CHECK(second.cst().text() == source);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("yara_integer_test");
}
