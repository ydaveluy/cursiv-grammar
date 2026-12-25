// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check each tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "rfc1035/CoreServices.hpp"
#include "rfc1035/ast.hpp"

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<rfc1035::Rfc1035CoreServices,
                             rfc1035::Rfc1035SharedCoreServices,
                             rfc1035::install_core_module>();

  int examples = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& dirent : std::filesystem::directory_iterator(dir)) {
      if (!dirent.is_regular_file() || dirent.path().extension() != ".rfc1035")
        continue;
      const std::string path = dirent.path().string();
      ++examples;

      const std::string text = cursiv::test::readFile(path);

      const cursiv::ParseResult result =
          cursiv::test::expectCleanParse(*language.language.parser, text, path);

      const auto* const root = result.valueAs<rfc1035::ast::Domain>();
      CHECK(root != nullptr);
    }
  }

  CHECK(examples != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("rfc1035_grammar_test");
}
