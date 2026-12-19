// The smoke test of the language: parse every document in `example/` (the
// upstream corpus) and `tests/` (constructs the corpus does not reach),
// and fail on a recovered parse, a wrong root type, or a non-empty
// diagnostics list -- a converter that quietly refuses would otherwise
// pass.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "native_cases.hpp"
#include "wln/CoreServices.hpp"
#include "wln/ast.hpp"

namespace {

int fail(const std::string& what) {
  std::fprintf(stderr, "wln: %s\n", what.c_str());
  return 1;
}

}  // namespace

int main() {
  const auto language =
      cursiv::createLanguage<wln::WlnCoreServices, wln::WlnSharedCoreServices,
                             wln::install_core_module>();

  if (native_regressions::run(language)) return 1;
  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (entry.path().extension() != ".wln") continue;
      ++count;

      std::ifstream file(entry.path());
      if (!file) return fail(entry.path().string() + ": not readable");
      const std::string text((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());

      const cursiv::ParseResult result =
          language.language.parser->parse(text, cursiv::kNoCancel);
      if (result.cst().recovered())
        return fail(entry.path().string() + ": did not parse clean");
      if (!result.diagnostics.empty())
        return fail(entry.path().string() + ": left diagnostics");

      const cursiv::AstNode* const root = result.value;
      if (root == nullptr ||
          root->type != &cursiv::kAstTypeTag<wln::ast::Document>)
        return fail(entry.path().string() + ": built no document");
    }
  if (count == 0) return fail("no .wln example found");

  std::printf("wln: %d example(s) parse\n", count);
  return 0;
}
