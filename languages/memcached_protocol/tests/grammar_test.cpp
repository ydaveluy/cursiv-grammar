// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check the tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "memcachedprotocol/CoreServices.hpp"
#include "memcachedprotocol/ast.hpp"
#include "native_cases.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language = cursiv::createLanguage<
        memcachedprotocol::MemcachedProtocolCoreServices,
        memcachedprotocol::MemcachedProtocolSharedCoreServices,
        memcachedprotocol::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "get a\r\nversion\r\n");

    const auto* commands =
        audit_result.valueAs<memcachedprotocol::ast::CommandLine>();
    REQUIRE(commands);
    REQUIRE(commands->commands.size() == 2);
    const auto* get =
        cursiv::ast_cast<memcachedprotocol::ast::RetrievalCommand>(
            commands->commands[0]);
    REQUIRE(get);
    REQUIRE(get->keys.size() == 1);
    CHECK(get->keys[0] == "a");
    CHECK(cursiv::ast_cast<memcachedprotocol::ast::VersionCommand>(
        commands->commands[1]));
  }

  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language = cursiv::createLanguage<
      memcachedprotocol::MemcachedProtocolCoreServices,
      memcachedprotocol::MemcachedProtocolSharedCoreServices,
      memcachedprotocol::install_core_module>();

  audit_regressions::run(language.language, *language.shared);

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() ||
          entry.path().extension() != ".memcachedprotocol")
        continue;
      const std::filesystem::path& file = entry.path();
      ++total;

      const std::string text = cursiv::test::readFile(file.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, file.filename().string());

      const auto* const root =
          result.valueAs<memcachedprotocol::ast::CommandLine>();
      CHECK(root != nullptr);
    }
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "slabs reassign -1 2\nlru_crawler metadump all\nlru mode segmented\n"
        "watch fetchers mutations\ncache_memlimit 64 noreply\nshutdown "
        "graceful\n"
        "version ignored arguments\nquit ignored\n");
    const auto* root = result.valueAs<memcachedprotocol::ast::CommandLine>();
    const auto* admin =
        root && root->commands.size() == 8
            ? cursiv::ast_cast<memcachedprotocol::ast::AdministrationCommand>(
                  root->commands[0])
            : nullptr;
    const auto* version =
        root && root->commands.size() == 8
            ? cursiv::ast_cast<memcachedprotocol::ast::VersionCommand>(
                  root->commands[6])
            : nullptr;

    REQUIRE(admin);
    CHECK(admin->operation == "slabs");
    REQUIRE(admin->arguments.size() == 3);
    CHECK(admin->arguments[1] == "-1");
    REQUIRE(version);
    CHECK(version->arguments.size() == 2);
  }
  for (const auto source : {"get-key\n", "version-extra\n"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto source :
       {"set key 0-1 2\n", "incr key +-1\n", "stats detail invalid\n",
        "stats cachedump 1\n", "shutdown invalid\n", "watch invalid\n",
        "slabs reassign 1\n", "lru mode invalid\n"}) {
    const auto validated =
        cursiv::test::validationHelper(language.language, source);
    CHECK(!validated.diagnostics.empty());
  }
  for (const auto source :
       {"incr key -18446744073709551615\n", "touch key \t+30\n",
        "incr key 12\tignored\n", "cache_memlimit 64 noreply\n",
        "slabs automove ratio 0.8\n", "lru_crawler enable\n"}) {
    const auto validated =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validated.diagnostics.empty());
  }
  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("memcachedprotocol_grammar_test");
}
