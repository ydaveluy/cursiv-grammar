#include "audit_regressions.hpp"
#include "code_audit.hpp"
#include "native_followup.hpp"
// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a Script at the root.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "sqlite/CoreServices.hpp"
#include "sqlite/ast.hpp"

namespace {

namespace fs = std::filesystem;

void the_examples_parse() {
  const auto language = cursiv::createLanguage<sqlite::SqliteCoreServices,
                                               sqlite::SqliteSharedCoreServices,
                                               sqlite::install_core_module>();

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "CREATE TABLE flags(id INTEGER PRIMARY KEY) STRICT, WITHOUT ROWID, "
        "STRICT;");
    const sqlite::ast::CreateTableStmt* table = nullptr;
    for (const auto* node : parsed.nodes())
      if (const auto* n = cursiv::ast_cast<sqlite::ast::CreateTableStmt>(node))
        table = n;

    REQUIRE(table);
    REQUIRE(table->strict());
    REQUIRE(table->withoutRowid());
    REQUIRE(table->options.size() == 3);
    CHECK(table->options[0] == sqlite::ast::TableOption::strict);
    CHECK(table->options[1] == sqlite::ast::TableOption::withoutRowid);
    CHECK(table->options[2] == sqlite::ast::TableOption::strict);
  }

  int count = 0;
  for (const char* const dir :
       {CURSIV_EXAMPLE_DIR "/example", CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".sql")
        continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<sqlite::ast::Script>();
      CHECK(root != nullptr);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  native_followup::run();
  audit_regressions::run();
  code_audit::run();
  the_examples_parse();
  return cursiv::test::report("sqlite_grammar_test");
}
