// The smoke test of the language: every example parses clean, and the tree
// holds what it declares.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "icon/CoreServices.hpp"
#include "icon/ast.hpp"
#include "native_followup_cases.hpp"

namespace {

struct Doc {
  const char* path;
  bool wantsDiagnostic;
};

const Doc kDocs[] = {
    {CURSIV_EXAMPLE_DIR "/hello.icn", false},
    {CURSIV_EXAMPLE_DIR "/lists.icn", false},
    {CURSIV_EXAMPLE_DIR "/post.icn", false},
    {CURSIV_TEST_DIR "/features.icn", false},
};

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<icon::IconCoreServices,
                               icon::IconSharedCoreServices,
                               icon::install_core_module>();
    cursiv::test::expectCleanParse(*audit_language.language.parser,
                                   "procedure main()\nwrite()\nend\n");
  }

  const auto language = cursiv::createLanguage<icon::IconCoreServices,
                                               icon::IconSharedCoreServices,
                                               icon::install_core_module>();

  icon_native_followup::run(language.language);

  for (const Doc& doc : kDocs) {
    const std::string text = cursiv::test::readFile(doc.path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const bool clean = !result.cst().recovered() && result.diagnostics.empty();
    REQUIRE(clean != doc.wantsDiagnostic);

    const auto* const root = result.valueAs<icon::ast::Program>();
    REQUIRE(root != nullptr);

    const auto& program = *root;
    CHECK(!program.declarations.empty());
  }

  // Read a few field values back: a converter that silently refuses is only
  // visible here, not in a structural check.

  const std::string text =
      cursiv::test::readFile(CURSIV_TEST_DIR "/features.icn");
  CHECK(!text.empty());
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  const auto& program = *static_cast<const icon::ast::Program*>(result.value);

  const icon::ast::LinkDeclaration* link = nullptr;
  const icon::ast::RecordDeclaration* record = nullptr;
  const icon::ast::Procedure* demo = nullptr;
  for (icon::ast::Declaration* const decl : program.declarations) {
    if (link == nullptr)
      link = decl->type == &cursiv::kAstTypeTag<icon::ast::LinkDeclaration>
                 ? static_cast<const icon::ast::LinkDeclaration*>(decl)
                 : nullptr;
    if (record == nullptr)
      record = decl->type == &cursiv::kAstTypeTag<icon::ast::RecordDeclaration>
                   ? static_cast<const icon::ast::RecordDeclaration*>(decl)
                   : nullptr;
    if (decl->type == &cursiv::kAstTypeTag<icon::ast::Procedure>) {
      const auto* const proc = static_cast<const icon::ast::Procedure*>(decl);
      if (proc->name == "demo") demo = proc;
    }
  }
  REQUIRE(link != nullptr);
  REQUIRE(link->files.size() == 2);
  CHECK(link->files[0] == "util");
  CHECK(link->files[1] == "extra");
  REQUIRE(record != nullptr);
  CHECK(record->name == "point");
  REQUIRE(record->fields.size() == 2);
  CHECK(record->fields[0] == "x");
  CHECK(record->fields[1] == "y");
  REQUIRE(demo != nullptr);
  REQUIRE(demo->params.size() == 3);
  REQUIRE(demo->params[2]->vararg);
  REQUIRE(demo->locals.size() == 2);
  CHECK(demo->locals[1]->isStatic != false);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("icon_grammar_test");
}
