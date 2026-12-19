// The smoke test of the language: build the container the way a workspace
// does, parse every file under example/ and tests/, and check the tree.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "aterm/CoreServices.hpp"
#include "aterm/Value.hpp"
#include "aterm/ast.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

int fail(const std::string& what) {
  std::fprintf(stderr, "aterm: %s\n", what.c_str());
  return 1;
}

}  // namespace

int main() {
  const auto language = cursiv::createLanguage<aterm::AtermCoreServices,
                                               aterm::AtermSharedCoreServices,
                                               aterm::install_core_module>();

  {
    const std::string source = R"at("a\n\"b\q"(1,-2,.5){[x,y]}:kind?)at";
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    const auto* doc = parsed.valueAs<aterm::ast::Doc>();
    const auto* fun =
        doc ? cursiv::ast_cast<aterm::ast::Function>(doc->term) : nullptr;
    if (!parsed.accepted || parsed.cst().recovered() ||
        !parsed.diagnostics.empty() || !fun || !aterm::quoted(*fun) ||
        aterm::function_name(*fun) != "a\n\"bq" || fun->args.size() != 3 ||
        fun->annotations.size() != 1 || !fun->typeAnnotation)
      return fail(
          "ASCII C-style name, arguments or annotations lost their payload");
    const auto* type =
        cursiv::ast_cast<aterm::ast::Function>(fun->typeAnnotation);
    if (!type || type->afun != "kind" || !type->resultAnnotation ||
        fun->resultAnnotation)
      return fail("ToolBus suffix annotation bound to the wrong term");
  }
  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".aterm")
        continue;

      std::ifstream file(entry.path());
      if (!file) return fail("cannot read " + entry.path().string());
      const std::string text((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());

      const cursiv::ParseResult result =
          language.language.parser->parse(text, cursiv::kNoCancel);
      if (result.cst().recovered())
        return fail(entry.path().filename().string() + " does not parse clean");

      const cursiv::AstNode* const root = result.value;
      if (root == nullptr ||
          root->type != &cursiv::kAstTypeTag<aterm::ast::Doc>)
        return fail(entry.path().filename().string() + " built no Doc root");

      ++count;
    }
  }
  if (count == 0) return fail("no example found under " CURSIV_EXAMPLE_DIR);

  std::printf("aterm: %d example(s) parse clean\n", count);
  return 0;
}
