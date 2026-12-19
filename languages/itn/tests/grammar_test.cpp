// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "itn/CoreServices.hpp"
#include "itn/ast.hpp"
#include "native_regressions.hpp"

namespace {

void fail(const std::filesystem::path& file, const char* what) {
  std::fprintf(stderr, "itn: %s: %s\n", file.string().c_str(), what);
}

}  // namespace

int main() {
  if (!native_regressions::run()) return 1;
  {
    const auto audit_language =
        cursiv::createLanguage<itn::ItnCoreServices, itn::ItnSharedCoreServices,
                               itn::install_core_module>();
    const auto audit_result = audit_language.language.parser->parse(
        "-123|+456|Paris|0|\n", cursiv::kNoCancel);
    if (!audit_result.accepted || audit_result.cst().recovered() ||
        !audit_result.diagnostics.empty() || audit_result.value == nullptr) {
      std::fprintf(stderr, "audit regression: clean parse expected\n");
      return 1;
    }
    const auto* route = audit_result.valueAs<itn::ast::Itinerary>();
    if (!route || route->lines.size() != 1 ||
        route->lines[0]->longitude != -123 || route->lines[0]->latitude != 456)
      return 1;
  }

  const auto language =
      cursiv::createLanguage<itn::ItnCoreServices, itn::ItnSharedCoreServices,
                             itn::install_core_module>();

  int total = 0;
  int failures = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".itn")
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
          root->type != &cursiv::kAstTypeTag<itn::ast::Itinerary>) {
        fail(path, "the parse built no Itinerary");
        ++failures;
      }
    }

  if (total == 0) {
    std::fprintf(stderr, "itn: no example files found\n");
    return 1;
  }
  if (failures > 0) return 1;
  std::printf("itn: %d example(s) parse\n", total);
  return 0;
}
