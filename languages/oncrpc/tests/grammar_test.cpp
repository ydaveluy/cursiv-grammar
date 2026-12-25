#include "audit_regressions.hpp"
// The smoke test of the language: every document under example/ parses
// clean, and the sample builds a Specification with the definitions it
// declares.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "oncrpc/CoreServices.hpp"
#include "oncrpc/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<oncrpc::OncrpcCoreServices,
                                               oncrpc::OncrpcSharedCoreServices,
                                               oncrpc::install_core_module>();

  for (const char* path :
       {CURSIV_SAMPLE, CURSIV_EXAMPLE_TYPES, CURSIV_EXAMPLE_DIR "/nfs_prot.x",
        CURSIV_EXAMPLE_DIR "/rex.x"}) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<oncrpc::ast::Specification>();
    CHECK(root != nullptr);
  }

  const std::string text = cursiv::test::readFile(CURSIV_SAMPLE);
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto& spec =
      *static_cast<const oncrpc::ast::Specification*>(result.value);
  REQUIRE(spec.items.size() == 2);
  REQUIRE(spec.items[0]->type == &cursiv::kAstTypeTag<oncrpc::ast::StructDef>);
  CHECK(spec.items[1]->type == &cursiv::kAstTypeTag<oncrpc::ast::ProgramDef>);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("oncrpc_grammar_test");
}
