// The smoke test of the language: every file of example/ parses clean and
// builds a Series.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "databank/CoreServices.hpp"
#include "databank/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<databank::DatabankCoreServices,
                             databank::DatabankSharedCoreServices,
                             databank::install_core_module>();

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".databank")
        continue;
      const std::string path = entry.path().string();

      const std::string text = cursiv::test::readFile(path);
      CHECK(!text.empty());

      const cursiv::ParseResult result =
          cursiv::test::expectCleanParse(*language.language.parser, text, path);

      const auto* const root = result.valueAs<databank::ast::Series>();
      REQUIRE(root != nullptr);
      ++count;
    }
  }

  for (const std::string source :
       {"-12\n2020.01\n2020.03\n1\nNA\n-2.5e1", "0\r\n1\r\n+1.0\r\n"}) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* series = cursiv::ast_cast<databank::ast::Series>(result.value);

    REQUIRE(series);
    CHECK(!series->datatype ||
          (series->samples.size() == 3 &&
           std::holds_alternative<std::monostate>(series->samples[1]) &&
           std::get<double>(series->samples[2]) == -25));
  }
  {
    const auto result =
        language.language.parser->parse("0\n1\n1 2\n", cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("databank_grammar_test");
}
