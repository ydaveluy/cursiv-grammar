// The grammar's smoke test: every document of example/ parses clean (no
// recovery, no diagnostics) and builds a Model.

#include <filesystem>
#include <string>

#include "alpaca/CoreServices.hpp"
#include "alpaca/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<alpaca::AlpacaCoreServices,
                                               alpaca::AlpacaSharedCoreServices,
                                               alpaca::install_core_module>();

  // ALPACA 1.1's initial configuration is the entire remainder, and a
  // lowercase v denotes a relative state, including when used alone.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "state Dead \" \" to v when 4294967296 Dead; "
        "state Alive \"*\" begin\n *\n**\n");

    const auto* model = result.valueAs<alpaca::ast::Model>();
    REQUIRE(model);
    REQUIRE(model->states.size() == 2);
    REQUIRE(model->beginTerminated);
    CHECK(model->initialConfiguration == "\n *\n**\n");
    REQUIRE(model->states[0]->rules.size() == 1);
    const auto* rule = model->states[0]->rules[0];
    const auto* target =
        cursiv::ast_cast<alpaca::ast::ArrowStateRef>(rule->target);
    const auto* guard =
        cursiv::ast_cast<alpaca::ast::AdjacencyPred>(rule->guard);
    REQUIRE(target);
    CHECK(target->chain == "v");
    REQUIRE(guard);
    CHECK(guard->count == "4294967296");
  }

  int seen = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (entry.path().extension() != ".alp") continue;
      ++seen;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<alpaca::ast::Model>();
      CHECK(root != nullptr);
    }
  }
  CHECK(seen != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("alpaca_grammar_test");
}
