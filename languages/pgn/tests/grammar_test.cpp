
#include "code_audit.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "pgn/CoreServices.hpp"
#include "pgn/ast.hpp"
// The smoke test of the language: build the container the way a workspace
// does, read every document under tests/ and example/, and check each tree.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<pgn::PgnCoreServices, pgn::PgnSharedCoreServices,
                             pgn::install_core_module>();
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, "1... e5 *");

    const auto* db = r.valueAs<pgn::ast::Database>();
    REQUIRE(db);
    REQUIRE(!db->games.empty());
    REQUIRE(!db->games[0]->elements.empty());
    const auto* m =
        cursiv::ast_cast<pgn::ast::MoveNumber>(db->games[0]->elements[0]);
    REQUIRE(m);
    CHECK(m->dots == "...");
  }
}

namespace {

void the_examples_parse() {
  std::vector<std::filesystem::path> files;
  for (const char* dir : {CURSIV_TEST_DIR, CURSIV_EXAMPLE_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.path().extension() == ".pgn") files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<pgn::PgnCoreServices, pgn::PgnSharedCoreServices,
                             pgn::install_core_module>();

  for (const std::filesystem::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<pgn::ast::Database>();
    REQUIRE(root != nullptr);

    const auto& database = *root;
    CHECK(!database.games.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  code_audit::run();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("pgn_grammar_test");
}
