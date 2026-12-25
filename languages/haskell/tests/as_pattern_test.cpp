#include <unordered_set>

#include "AsPatternView.hpp"
#include "as_pattern_cases.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "haskell/CoreServices.hpp"
#include "haskell/generated/Haskell/Module.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<haskell::HaskellCoreServices,
                             haskell::HaskellSharedCoreServices,
                             haskell::install_core_module>();
  const auto factory = haskell::generated::Haskell::createParser();
  unsigned faithful = 0, gaps = 0;
  for (const auto& c : cases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/as-patterns/" + c.file);
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    CHECK(r.cst().text() == source);
    J::Array patterns;
    std::vector<std::string_view> arguments;
    std::vector<std::string> ownedArgs;
    unsigned types = 0;
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      if (auto* p = cursiv::ast_cast<haskell::ast::AsPat>(&n))
        patterns.push_back(expr(p));
      if (auto* p = cursiv::ast_cast<haskell::ast::TypeApp>(&n)) {
        ++types;
        ownedArgs.push_back(type_name(p->arg));
      }
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     r.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *r.value);
    for (auto& s : ownedArgs) arguments.push_back(s);
    REQUIRE(owned);
    REQUIRE(seen.size() == r.nodes().size());
    if (c.native && !c.invisible) {
      ++faithful;
      REQUIRE(patterns.size() == c.patterns);
      CHECK(types == c.types);
      CHECK(J(patterns) == J::parse(c.expected));
      CHECK(arguments == c.arguments);
    } else if (c.invisible)
      ++gaps;
    const auto second = cursiv::test::expectCleanParse(*factory, source);

    CHECK(second.cst().text() == source);
  }

  CHECK(faithful == 15 && gaps == 2);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("haskell_as_pattern_test");
}
