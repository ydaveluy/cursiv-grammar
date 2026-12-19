// The smoke test of the language: parse every file in example/, and check each
// tree. Diagnostics are read too: a value converter that refuses leaves
// `recovered()` false, so the diagnostics list is the only place that shows it.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "calculator/CoreServices.hpp"
#include "calculator/ast.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

void fail(const std::filesystem::path& file, const char* what) {
  std::fprintf(stderr, "calculator: %s: %s\n", file.string().c_str(), what);
}

}  // namespace

int main() {
  const auto language =
      cursiv::createLanguage<calculator::CalculatorCoreServices,
                             calculator::CalculatorSharedCoreServices,
                             calculator::install_core_module>();

  int total = 0;
  int failures = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".calc")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();
      std::ifstream file(path);
      if (!file) {
        fail(path, "not readable");
        ++failures;
        continue;
      }
      const std::string text((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());

      const cursiv::ParseResult result =
          language.language.parser->parse(text, cursiv::kNoCancel);
      if (result.cst().recovered()) {
        fail(path, "the parse was recovered");
        ++failures;
        continue;
      }
      if (!result.diagnostics.empty()) {
        fail(path, "the parse left diagnostics");
        ++failures;
        continue;
      }

      const cursiv::AstNode* const root = result.value;
      if (root == nullptr ||
          root->type != &cursiv::kAstTypeTag<calculator::ast::Equation>) {
        fail(path, "the parse built no Equation");
        ++failures;
      }
    }

  if (total == 0) {
    std::fprintf(stderr, "calculator: no example files found\n");
    return 1;
  }
  if (failures > 0) return 1;
  std::printf("calculator: %d example(s) parse\n", total);
  return 0;
}
