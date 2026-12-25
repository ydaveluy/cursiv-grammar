

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "inheritance_breaks.hpp"
#include "modelica/CoreServices.hpp"
#include "modelica/ast.hpp"
#include "native_regressions.hpp"
// The grammar end to end: every document under example/ (the corpus) and
// tests/ (constructs the corpus never reaches) parses clean -- recovered()
// false, no diagnostics, the right root type -- and a few real field values
// come back out of one document's AST.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace fs = std::filesystem;

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<modelica::ModelicaCoreServices,
                             modelica::ModelicaSharedCoreServices,
                             modelica::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "function f algorithm (a,,c) := g(); end f;");

    const auto* doc = r.valueAs<modelica::ast::StoredDefinition>();
    REQUIRE(doc);
    REQUIRE(!doc->classes.empty());
    const auto* spec = cursiv::ast_cast<modelica::ast::LongClassSpec>(
        doc->classes[0]->def->specifier);
    bool found = false;
    if (spec && spec->composition)
      for (const auto* section : spec->composition->sections)
        for (const auto* stmt : section->statements) {
          if (const auto* m =
                  cursiv::ast_cast<modelica::ast::MultiAssignStmt>(stmt)) {
            found = m->targets.size() == 3 &&
                    cursiv::ast_cast<modelica::ast::OmittedOutput>(
                        m->targets[1]) != nullptr;
          }
        }
    CHECK(found);
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<modelica::ModelicaCoreServices,
                             modelica::ModelicaSharedCoreServices,
                             modelica::install_core_module>();

  modelica_native::run(*language.language.parser);
  modelica_inheritance::run(language.language);

  std::vector<fs::path> docs;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".mo")
        docs.push_back(entry.path());
  REQUIRE(!docs.empty());

  fs::path readbackDoc;
  for (const fs::path& doc : docs) {
    const std::string text = cursiv::test::readFile(doc.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, doc.filename().string());

    const auto* const root = result.valueAs<modelica::ast::StoredDefinition>();
    REQUIRE(root != nullptr);

    if (doc.filename() == "example1.mo") readbackDoc = doc;
  }
  REQUIRE(!readbackDoc.empty());

  // Read a few real field values out of one document's AST: a converter or a
  // link that silently misfires would still leave `recovered()` false and
  // the root type right, so only reading the fields back catches it.
  const std::string text = cursiv::test::readFile(readbackDoc.string());
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto& stored =
      *static_cast<const modelica::ast::StoredDefinition*>(result.value);
  REQUIRE(stored.classes.size() == 1);

  const modelica::ast::ClassDef& def = *stored.classes[0]->def;
  CHECK(def.kind == "model");
  REQUIRE(def.specifier != nullptr);
  REQUIRE(def.specifier->type ==
          &cursiv::kAstTypeTag<modelica::ast::LongClassSpec>);
  const auto& spec =
      *static_cast<const modelica::ast::LongClassSpec*>(def.specifier);
  CHECK(spec.name == "FirstOrder");
  CHECK(spec.endName == "FirstOrder");

  bool foundParam = false;
  bool foundEquation = false;
  for (const modelica::ast::CompositionSection* const section :
       spec.composition->sections) {
    for (const modelica::ast::Element* const element : section->elements) {
      if (element->type != &cursiv::kAstTypeTag<modelica::ast::ElementDecl>)
        continue;
      const auto& decl =
          *static_cast<const modelica::ast::ElementDecl*>(element);
      if (decl.component == nullptr) continue;
      if (decl.component->variability != "parameter") continue;
      for (const modelica::ast::ComponentDecl* const comp :
           decl.component->components) {
        if (comp->name == "c") {
          foundParam = true;
          REQUIRE(comp->mod != nullptr);
          REQUIRE(comp->mod->value != nullptr);
          REQUIRE(comp->mod->value->type ==
                  &cursiv::kAstTypeTag<modelica::ast::NumberLit>);
          const auto& num =
              *static_cast<const modelica::ast::NumberLit*>(comp->mod->value);
          CHECK(num.value == 1.0);
        }
      }
    }
    for (const modelica::ast::Equation* const eq : section->equations)
      if (eq->type == &cursiv::kAstTypeTag<modelica::ast::EqEquality>)
        foundEquation = true;
  }
  REQUIRE(foundParam);
  CHECK(foundEquation);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("modelica_grammar_test");
}
