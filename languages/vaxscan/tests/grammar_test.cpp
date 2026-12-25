#include "native_followup_cases.hpp"
// The smoke test of the language: every corpus document parses clean, the
// constructs the corpus never exercises parse clean too, and one document is
// read back field by field to catch a converter that silently mismaps its
// value.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "vaxscan/CoreServices.hpp"
#include "vaxscan/ast.hpp"

namespace {

const char* const kExamples[] = {
    "caps.scn",   "comment.scn", "compress.scn", "convert.scn",   "cref.scn",
    "crlf.scn",   "crypt.scn",   "dcl.scn",      "dif.scn",       "global.scn",
    "hanoi.scn",  "macro.scn",   "micro1.scn",   "micro2.scn",    "mms.scn",
    "record.scn", "replace.scn", "time.scn",     "traceback.scn", "trap.scn",
    "trees.scn",
};

const vaxscan::ast::Module* parse_module(
    const cursiv::CoreLanguage<vaxscan::VaxscanCoreServices,
                               vaxscan::VaxscanSharedCoreServices>& language,
    const std::string& text, const char* what, cursiv::ParseResult& out) {
  out = cursiv::test::expectCleanParse(*language.language.parser, text, what);
  const auto* const root = out.valueAs<vaxscan::ast::Module>();
  if (root == nullptr ||
      root->type != &cursiv::kAstTypeTag<vaxscan::ast::Module>)
    return nullptr;
  return root;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<vaxscan::VaxscanCoreServices,
                             vaxscan::VaxscanSharedCoreServices,
                             vaxscan::install_core_module>();
  vaxscan_followup::run(language);

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::ParseResult result;
    CHECK(parse_module(language, text, name, result) != nullptr);
  }

  // features.scn: OVERLAY, every COLLATE form, REDEFINE, EXTERNAL/GLOBAL
  // constants, AUTOMATIC/GLOBAL storage attributes -- none in the corpus.
  {
    const std::string text = cursiv::test::readFile(CURSIV_FEATURES_SAMPLE);
    REQUIRE(!text.empty());
    cursiv::ParseResult result;
    CHECK(parse_module(language, text, "features.scn", result) != nullptr);
  }

  // hanoi.scn, read back field by field.
  const std::string hanoiText =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/hanoi.scn");
  cursiv::ParseResult hanoiResult;
  const vaxscan::ast::Module* const mod =
      parse_module(language, hanoiText, "hanoi.scn", hanoiResult);
  REQUIRE(mod != nullptr);
  CHECK(mod->name == "hanoi");
  REQUIRE(mod->statements.size() == 3);

  REQUIRE(mod->statements[0]->type ==
          &cursiv::kAstTypeTag<vaxscan::ast::ConstantDecl>);
  const auto& disks =
      *static_cast<const vaxscan::ast::ConstantDecl*>(mod->statements[0]);
  CHECK(disks.name == "disks");
  const auto* const name = cursiv::ast_cast<vaxscan::ast::StrLit>(disks.value);
  REQUIRE(name != nullptr);
  CHECK(name->value == "SDI");

  REQUIRE(mod->statements[1]->type ==
          &cursiv::kAstTypeTag<vaxscan::ast::ProcedureDecl>);
  const auto& proc =
      *static_cast<const vaxscan::ast::ProcedureDecl*>(mod->statements[1]);
  CHECK(proc.name == "hanoi");
  REQUIRE(proc.params.size() == 4);
  CHECK(proc.params[0]->name == "number");
  CHECK(proc.params[0]->passingMech == "value");
  CHECK(!proc.body.empty());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("vaxscan_grammar_test");
}
