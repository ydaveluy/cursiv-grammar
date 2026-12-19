// The smoke test of the language: build the container the way a workspace
// does, read the sample, and check the tree.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "star/CoreServices.hpp"
#include "star/ast.hpp"

namespace {

int fail(const char* what) {
  std::fprintf(stderr, "star: %s\n", what);
  return 1;
}

int check(const char* path) {
  std::ifstream file(path);
  if (!file) return fail("a sample document is not readable");
  const std::string text((std::istreambuf_iterator<char>(file)),
                         std::istreambuf_iterator<char>());

  const auto language = cursiv::createLanguage<star::StarCoreServices,
                                               star::StarSharedCoreServices,
                                               star::install_core_module>();

  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  if (result.cst().recovered()) return fail("a sample does not parse");

  const cursiv::AstNode* const root = result.value;
  if (root == nullptr || root->type != &cursiv::kAstTypeTag<star::ast::Doc>)
    return fail("the parse built no document");

  const auto& doc = *static_cast<const star::ast::Doc*>(root);
  if (doc.blocks.empty()) return fail("the document holds no data block");

  return 0;
}

}  // namespace

int main() {
  {
    const auto language = cursiv::createLanguage<star::StarCoreServices,
                                                 star::StarSharedCoreServices,
                                                 star::install_core_module>();
    // Inputs found by fuzzing that once broke the parser.
    for (const auto& file :
         std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
      cursiv::test::expectValidTree(
          *language.language.parser,
          cursiv::test::readFile(file.path().string()),
          file.path().filename().string());
  }
  for (const char* const path : {CURSIV_EXAMPLE_DIR "/example1.star",
                                 CURSIV_EXAMPLE_DIR "/example3.star",
                                 CURSIV_EXAMPLE_DIR "/example4.star",
                                 CURSIV_TEST_DIR "/coverage.star"}) {
    if (const int rc = check(path); rc != 0) return rc;
  }
  std::puts("star: the samples parse");
  return 0;
}
