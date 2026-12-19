#include "audit_regressions.hpp"
// The smoke test of the language: parse every file in example/ and tests/,
// and check each tree.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "physical_line_cases.hpp"
#include "vmf/CoreServices.hpp"
#include "vmf/ast.hpp"

namespace {

void fail(const std::filesystem::path& file, const char* what) {
  std::fprintf(stderr, "vmf: %s: %s\n", file.string().c_str(), what);
}

}  // namespace

int main() {
  const auto language =
      cursiv::createLanguage<vmf::VmfCoreServices, vmf::VmfSharedCoreServices,
                             vmf::install_core_module>();
  if (!audit_regressions::run(language.language, *language.shared)) return 1;
  if (!physical_line_cases::run(language.language)) return 1;

  int total = 0;
  int failures = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".vmf")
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

      // `recovered()` is set when the parser had to repair the input to keep
      // going: a clean document leaves it false.
      const cursiv::ParseResult result =
          language.language.parser->parse(text, cursiv::kNoCancel);
      if (result.cst().recovered()) {
        fail(path, "the parse was recovered");
        ++failures;
        continue;
      }

      const cursiv::AstNode* const root = result.value;
      if (root == nullptr ||
          root->type != &cursiv::kAstTypeTag<vmf::ast::Document>) {
        fail(path, "the parse built no Document");
        ++failures;
      }
    }
  }

  if (total == 0) {
    std::fprintf(stderr, "vmf: no example files found\n");
    return 1;
  }
  if (failures > 0) return 1;
  std::printf("vmf: %d example(s) parse\n", total);
  return 0;
}
