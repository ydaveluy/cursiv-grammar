#include "audit_regressions.hpp"
#include "builtin_cases.hpp"
#include "native_cases.hpp"
// The grammar itself: the upstream corpus parses clean, a hand-written
// document exercises every construct the language accepts, and a few field
// values are read back out of the tree.

#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "stringtemplate/CoreServices.hpp"
#include "stringtemplate/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<stringtemplate::StringtemplateCoreServices,
                             stringtemplate::StringtemplateSharedCoreServices,
                             stringtemplate::install_core_module>();

  native_regressions::run(language);
  stringtemplate_builtins::run(language.language);

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/report.st";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }

  // The upstream corpus: one file, `<title>`.
  const std::string corpus =
      cursiv::test::readFile(CURSIV_EXAMPLE_DIR "/example1.st");
  REQUIRE(!corpus.empty());

  {
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, corpus);

    const auto* const root = result.valueAs<stringtemplate::ast::Template>();
    REQUIRE(root != nullptr);

    const auto& tmpl = *root;
    REQUIRE(tmpl.elements.size() == 2);
    REQUIRE(tmpl.elements[1]->type ==
            &cursiv::kAstTypeTag<stringtemplate::ast::Text>);
    CHECK(static_cast<const stringtemplate::ast::Text*>(tmpl.elements[1])
              ->value == "\n\n");
    const stringtemplate::ast::Element* el = tmpl.elements[0];
    REQUIRE(el != nullptr);
    REQUIRE(el->type == &cursiv::kAstTypeTag<stringtemplate::ast::ExprTag>);
    const auto& tag = *static_cast<const stringtemplate::ast::ExprTag*>(el);
    const auto* const value =
        cursiv::ast_cast<stringtemplate::ast::MapExpr>(tag.value);
    REQUIRE(value != nullptr);
    const auto& map = *value;
    REQUIRE(map.sources.size() == 1);
    REQUIRE(map.sources[0]->type ==
            &cursiv::kAstTypeTag<stringtemplate::ast::NameExpr>);
    const auto& name =
        *static_cast<const stringtemplate::ast::NameExpr*>(map.sources[0]);
    CHECK(name.name == "title");
  }

  // A document of this port's own: every construct the language accepts
  // that the one-file upstream corpus does not exercise.
  const std::string full = cursiv::test::readFile(CURSIV_TEST_DIR "/full.st");
  REQUIRE(!full.empty());

  {
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, full);

    const auto* const root = result.valueAs<stringtemplate::ast::Template>();
    REQUIRE(root != nullptr);

    const auto& tmpl = *root;
    bool sawIf = false, sawRegion = false;
    for (const stringtemplate::ast::Element* el : tmpl.elements) {
      if (el == nullptr) continue;
      if (el->type == &cursiv::kAstTypeTag<stringtemplate::ast::IfStat>) {
        const auto& ifs = *static_cast<const stringtemplate::ast::IfStat*>(el);
        REQUIRE(ifs.branches.size() == 2);
        REQUIRE(ifs.hasElse);
        REQUIRE(!ifs.elseBody.empty());
        sawIf = true;
      }
      if (el->type == &cursiv::kAstTypeTag<stringtemplate::ast::Region>) {
        const auto& region =
            *static_cast<const stringtemplate::ast::Region*>(el);
        CHECK(region.name == "header");
        sawRegion = true;
      }
    }
    REQUIRE(sawIf);
    CHECK(sawRegion);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("stringtemplate_grammar_test");
}
