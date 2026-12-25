// The smoke test of the language: the corpus example parses clean,
// features.mod (what the one-file corpus never reaches) parses clean and is
// read back field by field, and definition.mod/implementation.mod cover the
// two other compilation-unit forms.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "modula2pim4/CoreServices.hpp"
#include "modula2pim4/ast.hpp"
#include "native_regressions.hpp"

namespace {

const char* const kExamples[] = {
    "errors.mod",
    "example1.mod",
    "grammar.mod",
};

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<modula2pim4::Modula2pim4CoreServices,
                             modula2pim4::Modula2pim4SharedCoreServices,
                             modula2pim4::install_core_module>();
  modula2pim4_native::run(*language.language.parser);
  for (const std::string_view number :
       {"9223372036854775808", "08000000000000000H",
        "1000000000000000000000B"}) {
    const std::string source =
        "MODULE M; CONST x = " + std::string(number) + "; END M.";
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(result.accepted);
    CHECK(!result.cst().recovered());
    REQUIRE(result.diagnostics.size() == 1);
    CHECK(result.diagnostics[0].kind ==
          cursiv::DiagnosticKind::ConversionError);
  }
  for (const std::string_view number :
       {"9223372036854775807", "07FFFFFFFFFFFFFFFH"}) {
    const std::string source =
        "MODULE M; CONST x = " + std::string(number) + "; END M.";
    cursiv::test::expectCleanParse(*language.language.parser, source);
  }

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<modula2pim4::ast::ProgramModule>();
    CHECK(root != nullptr);
  }

  // definition.mod: the DEFINITION MODULE compilation-unit form.
  const std::string defText =
      cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/definition.mod");
  const cursiv::ParseResult defResult =
      cursiv::test::expectCleanParse(*language.language.parser, defText);

  REQUIRE(defResult.value->type ==
          &cursiv::kAstTypeTag<modula2pim4::ast::DefinitionModule>);
  const auto& defs =
      *static_cast<const modula2pim4::ast::DefinitionModule*>(defResult.value);
  CHECK(defs.name == "Defs");
  CHECK(defs.endName == "Defs");
  REQUIRE(defs.exportQualified);
  REQUIRE(defs.exports.size() == 2);
  REQUIRE(defs.decls.size() == 6);
  const auto& opaque =
      *static_cast<const modula2pim4::ast::TypeDecl*>(defs.decls[2]);
  CHECK(opaque.name == "Handle");
  REQUIRE(opaque.type == nullptr);

  // implementation.mod: the IMPLEMENTATION MODULE compilation-unit form.
  const std::string implText = cursiv::test::readFile(
      std::string(CURSIV_TEST_DIR) + "/implementation.mod");
  const cursiv::ParseResult implResult =
      cursiv::test::expectCleanParse(*language.language.parser, implText);

  REQUIRE(implResult.value->type ==
          &cursiv::kAstTypeTag<modula2pim4::ast::ProgramModule>);
  const auto& impl =
      *static_cast<const modula2pim4::ast::ProgramModule*>(implResult.value);
  REQUIRE(impl.isImplementation);

  // features.mod: everything the corpus never reaches.
  const std::string featuresText =
      cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/features.mod");
  const cursiv::ParseResult featuresResult =
      cursiv::test::expectCleanParse(*language.language.parser, featuresText);

  REQUIRE(featuresResult.value->type ==
          &cursiv::kAstTypeTag<modula2pim4::ast::ProgramModule>);

  const auto& features = *static_cast<const modula2pim4::ast::ProgramModule*>(
      featuresResult.value);
  CHECK(features.name == "Features");
  CHECK(features.endName == "Features");
  REQUIRE(features.priority != nullptr);
  REQUIRE(features.imports.size() == 2);
  CHECK(features.imports[0]->from == "SYSTEM");
  REQUIRE(features.imports[0]->names.size() == 1);
  CHECK(features.imports[0]->names[0] == "ADR");
  CHECK(features.imports[1]->from.empty());
  CHECK(features.imports[1]->names[0] == "InOut");

  const auto& block = *features.block;
  REQUIRE(block.decls.size() == 25);

  // Integer literal conversions: hex (H) and octal (B).
  const auto& hex =
      *static_cast<const modula2pim4::ast::ConstDecl*>(block.decls[1]);
  CHECK(hex.name == "Hex");
  const auto& hexValue =
      *static_cast<const modula2pim4::ast::IntLit*>(hex.value);
  CHECK(hexValue.value == 255);

  const auto& oct =
      *static_cast<const modula2pim4::ast::ConstDecl*>(block.decls[2]);
  CHECK(oct.name == "Oct");
  const auto& octValue =
      *static_cast<const modula2pim4::ast::IntLit*>(oct.value);
  CHECK(octValue.value == 15);

  // A string literal with a '/': guards the printable-byte fix.
  const auto& path =
      *static_cast<const modula2pim4::ast::ConstDecl*>(block.decls[5]);
  CHECK(path.name == "Path");
  const auto& pathValue =
      *static_cast<const modula2pim4::ast::StringLit*>(path.value);
  CHECK(pathValue.value == "a/b/c");

  // A double-quoted string carrying an embedded single quote.
  const auto& quoted =
      *static_cast<const modula2pim4::ast::ConstDecl*>(block.decls[6]);
  const auto& quotedValue =
      *static_cast<const modula2pim4::ast::StringLit*>(quoted.value);
  CHECK(quotedValue.value == "she said \"hi\"");

  // A variant (tagged-union) record field.
  const auto& shapeDecl =
      *static_cast<const modula2pim4::ast::TypeDecl*>(block.decls[13]);
  CHECK(shapeDecl.name == "Shape");
  const auto& shapeType =
      *static_cast<const modula2pim4::ast::RecordType*>(shapeDecl.type);
  // A `;` before END leaves an empty field behind it.
  REQUIRE(shapeType.fields.size() == 2);
  REQUIRE(shapeType.fields[0]->type ==
          &cursiv::kAstTypeTag<modula2pim4::ast::CaseField>);
  REQUIRE(shapeType.fields[1]->type ==
          &cursiv::kAstTypeTag<modula2pim4::ast::EmptyField>);
  const auto& caseField =
      *static_cast<const modula2pim4::ast::CaseField*>(shapeType.fields[0]);
  CHECK(caseField.tag == "kind");
  CHECK(caseField.tagType == "INTEGER");
  REQUIRE(caseField.variants.size() == 2);
  REQUIRE(caseField.elseFields.size() == 2);

  // The nested (local) module declaration.
  const auto& inner =
      *static_cast<const modula2pim4::ast::ModuleDecl*>(block.decls[23]);
  CHECK(inner.name == "Inner");
  REQUIRE(inner.exportQualified);
  REQUIRE(inner.exports.size() == 1);
  CHECK(inner.exports[0] == "Ping");

  // The procedure declaration, its nested procedure, and its formal
  // parameters (VAR, ARRAY OF).
  const auto& helper =
      *static_cast<const modula2pim4::ast::ProcDecl*>(block.decls[24]);
  CHECK(helper.heading->name == "Helper");
  const auto& params = *helper.heading->params;
  REQUIRE(params.params.size() == 3);
  CHECK(params.params[1]->byRef == true);
  CHECK(params.params[1]->names[0] == "y");
  CHECK(params.resultType == "BOOLEAN");
  REQUIRE(helper.block->decls.size() == 2);
  REQUIRE(helper.block->decls[1]->type ==
          &cursiv::kAstTypeTag<modula2pim4::ast::ProcDecl>);

  // An empty statement is a statement, an empty field list a field: `BEGIN
  // END` holds one, a block with no BEGIN holds none.
  const auto parse = [&](const char* text) {
    return language.language.parser->parse(text, cursiv::kNoCancel);
  };
  const cursiv::ParseResult bare = parse("MODULE M; END M.");
  const cursiv::ParseResult empty =
      parse("MODULE M; TYPE R = RECORD END; BEGIN END M.");
  const auto* const bareModule =
      bare.valueAs<modula2pim4::ast::ProgramModule>();
  const auto* const emptyModule =
      empty.valueAs<modula2pim4::ast::ProgramModule>();
  REQUIRE(bareModule != nullptr);
  REQUIRE(emptyModule != nullptr);
  CHECK(bareModule->block->body.empty());
  REQUIRE(emptyModule->block->body.size() == 1);
  REQUIRE(emptyModule->block->body[0]->type ==
          &cursiv::kAstTypeTag<modula2pim4::ast::EmptyStmt>);
  const auto& recordType = *static_cast<const modula2pim4::ast::RecordType*>(
      static_cast<const modula2pim4::ast::TypeDecl*>(
          emptyModule->block->decls[0])
          ->type);
  REQUIRE(recordType.fields.size() == 1);
  CHECK(recordType.fields[0]->type ==
        &cursiv::kAstTypeTag<modula2pim4::ast::EmptyField>);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("modula2pim4_grammar_test");
}
