// The smoke test of the language: the upstream corpus ships no examples/ at
// all, so every document lives under tests/ instead; parse each and check
// its tree.

#include <filesystem>
#include <string>

#include "bcl/CoreServices.hpp"
#include "bcl/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<bcl::BclCoreServices, bcl::BclSharedCoreServices,
                             bcl::install_core_module>();

  int total = 0;

  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".bcl")
      continue;
    const std::filesystem::path& file = entry.path();
    ++total;

    const std::string text = cursiv::test::readFile(file.string());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    const auto* const root = result.valueAs<bcl::ast::Document>();
    CHECK(root != nullptr);
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bcl_grammar_test");
}
