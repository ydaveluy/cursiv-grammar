// The smoke test of the language: build the container the way a workspace
// does, parse every document under `example/`, and check each tree.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "lark/CoreServices.hpp"
#include "lark/ast.hpp"
#include "native_regressions.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<lark::LarkCoreServices,
                               lark::LarkSharedCoreServices,
                               lark::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "%extend NUMBER: /0x[0-9a-f]+/\n%override name: \"x\"\n");

    bool token = false, rule = false;
    for (const auto* node : audit_result.nodes())
      if (const auto* d = cursiv::ast_cast<lark::ast::OverrideStmt>(node)) {
        token =
            token || (d->extend && d->declaration && d->declaration->terminal);
        rule =
            rule || (!d->extend && d->declaration && !d->declaration->terminal);
      }
    REQUIRE(token);
    CHECK(rule);
  }

  const auto language = cursiv::createLanguage<lark::LarkCoreServices,
                                               lark::LarkSharedCoreServices,
                                               lark::install_core_module>();

  native_regressions(language.language);

  const std::filesystem::path dir = CURSIV_EXAMPLE_DIR;
  std::vector<std::filesystem::path> files;
  for (const auto& entry : std::filesystem::directory_iterator(dir))
    if (entry.is_regular_file()) files.push_back(entry.path());
  REQUIRE(!files.empty());

  for (const std::filesystem::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<lark::ast::Start>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("lark_grammar_test");
}
