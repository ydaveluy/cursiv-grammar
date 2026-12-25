// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check the tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "p/CoreServices.hpp"
#include "p/ast.hpp"

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<p::PCoreServices, p::PSharedCoreServices,
                             p::install_core_module>();

  {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, "R(λ(R))λ");
    const auto* root = result.valueAs<p::ast::Prog>();
    const auto* first = root && root->symbols.size() == 3
                            ? cursiv::ast_cast<p::ast::Atom>(root->symbols[0])
                            : nullptr;
    const auto* group =
        root && root->symbols.size() == 3
            ? cursiv::ast_cast<p::ast::Iterate>(root->symbols[1])
            : nullptr;
    const auto* lambda = group && group->symbols.size() == 2
                             ? cursiv::ast_cast<p::ast::Atom>(group->symbols[0])
                             : nullptr;
    const auto* inner =
        group && group->symbols.size() == 2
            ? cursiv::ast_cast<p::ast::Iterate>(group->symbols[1])
            : nullptr;
    const auto* nested = inner && inner->symbols.size() == 1
                             ? cursiv::ast_cast<p::ast::Atom>(inner->symbols[0])
                             : nullptr;

    REQUIRE(first);
    CHECK(first->kind == p::ast::AtomKind::r);
    REQUIRE(lambda);
    CHECK(lambda->kind == p::ast::AtomKind::l);
    REQUIRE(nested);
    CHECK(nested->kind == p::ast::AtomKind::r);
    CHECK(first->parent == root);
    CHECK(group->parent == root);
    CHECK(lambda->parent == group);
    CHECK(inner->parent == group);
    CHECK(nested->parent == inner);
  }
  for (const auto* invalid : {"", "()", "(R", "R)", "L", "r"}) {
    const auto result =
        language.language.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  int total = 0;

  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    const std::filesystem::path& file = entry.path();
    ++total;

    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    const auto* const root = result.valueAs<p::ast::Prog>();
    CHECK(root != nullptr);
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("p_grammar_test");
}
