// The smoke test of the language: every file in example/ parses clean and
// builds a Program.

#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "datalog/CoreServices.hpp"
#include "datalog/ast.hpp"

namespace {

std::vector<std::string> split(const std::string& s, char sep) {
  std::vector<std::string> parts;
  std::stringstream ss(s);
  std::string item;
  while (std::getline(ss, item, sep))
    if (!item.empty()) parts.push_back(item);
  return parts;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<datalog::DatalogCoreServices,
                             datalog::DatalogSharedCoreServices,
                             datalog::install_core_module>();
  datalog_regressions(language.language);
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());

  for (const std::string& path : split(CURSIV_SAMPLES, ',')) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<datalog::ast::Program>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("datalog_grammar_test");
}
