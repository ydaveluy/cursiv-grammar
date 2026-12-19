// The smoke test of the language: every file of example/ parses clean and
// builds a Series.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "databank/CoreServices.hpp"
#include "databank/ast.hpp"

namespace {

int fail(const std::string& what) {
  std::fprintf(stderr, "databank: %s\n", what.c_str());
  return 1;
}

}  // namespace

int main() {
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

      std::ifstream file(path);
      if (!file) return fail(path + ": not readable");
      const std::string text((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());

      const cursiv::ParseResult result =
          language.language.parser->parse(text, cursiv::kNoCancel);
      if (result.cst().recovered()) return fail(path + ": did not parse clean");

      const cursiv::AstNode* const root = result.value;
      if (root == nullptr ||
          root->type != &cursiv::kAstTypeTag<databank::ast::Series>)
        return fail(path + ": did not build a Series");
      ++count;
    }
  }

  for (const std::string source :
       {"-12\n2020.01\n2020.03\n1\nNA\n-2.5e1", "0\r\n1\r\n+1.0\r\n"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    const auto* series = cursiv::ast_cast<databank::ast::Series>(result.value);
    if (!result.accepted || result.cst().recovered() ||
        !result.diagnostics.empty() || !series)
      return fail("native row layout did not parse clean");
    if (series->datatype &&
        (series->samples.size() != 3 ||
         !std::holds_alternative<std::monostate>(series->samples[1]) ||
         std::get<double>(series->samples[2]) != -25))
      return fail("native row values were not preserved");
  }
  {
    const auto result =
        language.language.parser->parse("0\n1\n1 2\n", cursiv::kNoCancel);
    if (result.accepted && !result.cst().recovered() &&
        result.diagnostics.empty())
      return fail("two observations on one line must not form two valid rows");
  }

  if (count == 0) return fail("no examples found");
  std::printf("databank: %d examples parse\n", count);
  return 0;
}
