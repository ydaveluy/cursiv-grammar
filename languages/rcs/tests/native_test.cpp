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
#include "rcs/CoreServices.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<rcs::RcsCoreServices, rcs::RcsSharedCoreServices,
                             rcs::install_core_module>();
  unsigned equal = 0;
  for (const auto& c : nativeCases) {
    std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* file = cursiv::ast_cast<rcs::ast::File>(result.value);
    REQUIRE(file);

    CHECK(result.cst().text() == source);
    if (!c.native.empty()) {
      ++equal;
      CHECK(file_view(*file) == cursiv::JsonValue::parse(c.native));
    }
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    REQUIRE(validation.diagnostics.size() == (c.error.empty() ? 0u : 1u));
    REQUIRE(c.error.empty() ||
            (validation.diagnostics[0].code == c.error &&
             validation.diagnostics[0].range.begin <
                 validation.diagnostics[0].range.end &&
             validation.diagnostics[0].range.end <= source.size()));
    if (c.name.starts_with("unknown-")) {
      const rcs::ast::NewPhrase* phrase =
          c.name == "unknown-admin"   ? file->admin->newphrases[0]
          : c.name == "unknown-delta" ? file->deltas[0]->newphrases[0]
                                      : file->deltatexts[0]->newphrases[0];
      REQUIRE(phrase->words.size() == 5);
      CHECK(phrase->words[2] == "1.2");
      CHECK(phrase->words[3] == ":");
      CHECK(phrase->words[1] ==
            (c.name == "unknown-admin" ? "hello@world" : "x"));
    }
    bool owned = file->parent == nullptr;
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
    walk(walk, *file);
    REQUIRE(owned);
    CHECK(seen.size() == result.nodes().size());
  }

  CHECK(equal == 28);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("rcs_native_test");
}
