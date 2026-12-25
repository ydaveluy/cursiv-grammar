

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "oberon/CoreServices.hpp"
#include "oberon/ast.hpp"
// The smoke test of the language: every corpus document parses clean,
// features.mod (the constructs the one-file corpus never reaches) parses
// clean too, and hello.mod is read back field by field to catch a
// converter that silently mismaps its value.

#include <string>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

const char* const kExamples[] = {
    "hello.mod",
    "ojs.mod",
    "strings.mod",
};

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<oberon::OberonCoreServices,
                                               oberon::OberonSharedCoreServices,
                                               oberon::install_core_module>();
  for (const std::string_view number :
       {"9223372036854775808", "08000000000000000H", "100X"}) {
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

  {
    cursiv::test::expectCleanParse(
        *language.language.parser,
        "MODULE M; VAR T: INTEGER; PROCEDURE p(x: INTEGER); BEGIN END p; BEGIN "
        "p(T) END M.");
  }
  {
    const std::string source =
        "MODULE M; VAR x: INTEGER; "
        "PROCEDURE p(a: ARRAY OF ARRAY OF CHAR; b: ARRAYOFCHAR); END p; "
        "BEGIN x := -x*2 END M.";
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* module = r.valueAs<oberon::ast::Module>();
    const auto* proc =
        module && module->decls.size() == 2
            ? cursiv::ast_cast<oberon::ast::ProcDecl>(module->decls[1])
            : nullptr;
    const auto* assignment =
        module && module->body.size() == 1
            ? cursiv::ast_cast<oberon::ast::AssignStmt>(module->body[0])
            : nullptr;
    const auto* sign =
        assignment ? cursiv::ast_cast<oberon::ast::UnaryExpr>(assignment->value)
                   : nullptr;
    const auto* product =
        sign ? cursiv::ast_cast<oberon::ast::BinaryExpr>(sign->operand)
             : nullptr;

    REQUIRE(proc);
    REQUIRE(proc->params);
    REQUIRE(proc->params->params.size() == 2);
    CHECK(proc->params->params[0]->type == "ARRAY OF ARRAY OF CHAR");
    CHECK(proc->params->params[1]->type == "ARRAYOFCHAR");
    REQUIRE(sign);
    CHECK(sign->op == "-");
    REQUIRE(product);
    CHECK(product->op == "*");
    CHECK(product->parent == sign);
  }
  // The first dot after a name qualifies it, the next ones select a field.
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "MODULE M; VAR v: A . T; BEGIN x := B.y.z; "
        "CASE v OF C.k .. D.n: B.y^.z(v) END END M.");
    const auto* module = r.valueAs<oberon::ast::Module>();
    REQUIRE(module && module->decls.size() == 1 && module->body.size() == 2);
    const auto* var = cursiv::ast_cast<oberon::ast::VarDecl>(module->decls[0]);
    const auto* type =
        var ? cursiv::ast_cast<oberon::ast::NamedType>(var->type) : nullptr;
    CHECK(type && type->name == "A.T");
    const auto* assignment =
        cursiv::ast_cast<oberon::ast::AssignStmt>(module->body[0]);
    REQUIRE(assignment);
    const auto* target =
        cursiv::ast_cast<oberon::ast::NameExpr>(assignment->target);
    CHECK(target && target->name == "x");
    const auto* field =
        cursiv::ast_cast<oberon::ast::FieldExpr>(assignment->value);
    const auto* object =
        field ? cursiv::ast_cast<oberon::ast::NameExpr>(field->object)
              : nullptr;
    CHECK(field && field->field == "z");
    CHECK(object && object->name == "B.y");
    const auto* choice =
        cursiv::ast_cast<oberon::ast::CaseStmt>(module->body[1]);
    REQUIRE(choice && choice->arms.size() == 1 &&
            choice->arms[0]->labels.size() == 1);
    const auto* low = cursiv::ast_cast<oberon::ast::NameExpr>(
        choice->arms[0]->labels[0]->low);
    const auto* high = cursiv::ast_cast<oberon::ast::NameExpr>(
        choice->arms[0]->labels[0]->high);
    CHECK(low && low->name == "C.k");
    CHECK(high && high->name == "D.n");
  }
  // A `;` may follow the last field of a record.
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "MODULE M; TYPE R = RECORD a, b: INTEGER; c: CHAR; END; END M.");
    const auto* module = r.valueAs<oberon::ast::Module>();
    const auto* type =
        module && module->decls.size() == 1
            ? cursiv::ast_cast<oberon::ast::TypeDecl>(module->decls[0])
            : nullptr;
    const auto* record =
        type ? cursiv::ast_cast<oberon::ast::RecordType>(type->type) : nullptr;
    REQUIRE(record && record->fields.size() == 2);
    CHECK(record->fields[0]->names.size() == 2);
    CHECK(record->fields[1]->names.size() == 1);
  }
  for (const auto source :
       {"MODULE M; TYPE R = RECORD ; END; END M.",
        "MODULE M; TYPE R = RECORD a: CHAR;; END; END M.",
        "MODULE END; END END.", "MODULE M; BEGIN x := a+-b END M.",
        "MODULE M; BEGIN x := a*-b END M.", "MODULE M; BEGIN x := a=b=c END M.",
        "MODULE M; CONST s = \"a\nb\"; END M."}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<oberon::OberonCoreServices,
                                               oberon::OberonSharedCoreServices,
                                               oberon::install_core_module>();

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<oberon::ast::Module>();
    CHECK(root != nullptr);
  }

  // features.mod covers what hello.mod never reaches: CONST/TYPE/VAR
  // sections, record extension, arrays, pointers, procedure types, nested
  // procedures, IF/ELSIF/ELSE, CASE with ranges, WHILE with ELSIF, REPEAT,
  // FOR BY, sets, IN/IS, hex literals, nested comments, type guards.
  const std::string featuresText =
      cursiv::test::readFile(CURSIV_FEATURES_SAMPLE);
  REQUIRE(!featuresText.empty());
  const cursiv::ParseResult featuresResult =
      cursiv::test::expectCleanParse(*language.language.parser, featuresText);

  REQUIRE(featuresResult.value->type ==
          &cursiv::kAstTypeTag<oberon::ast::Module>);

  // Read back the converters that a structural check alone would not catch:
  // hex integer, hex char string and a scaled real.
  const auto& features =
      *static_cast<const oberon::ast::Module*>(featuresResult.value);
  REQUIRE(features.decls.size() >= 5);

  const auto& hexDecl =
      *static_cast<const oberon::ast::ConstDecl*>(features.decls[2]);
  CHECK(hexDecl.name == "Hex");
  const auto& hexValue =
      *static_cast<const oberon::ast::IntLit*>(hexDecl.value);
  CHECK(hexValue.value == 255);

  const auto& chDecl =
      *static_cast<const oberon::ast::ConstDecl*>(features.decls[3]);
  CHECK(chDecl.name == "Ch");
  const auto& chValue =
      *static_cast<const oberon::ast::StringLit*>(chDecl.value);
  CHECK(chValue.value == "A");

  const auto& msgDecl =
      *static_cast<const oberon::ast::ConstDecl*>(features.decls[4]);
  CHECK(msgDecl.name == "Msg");
  const auto& msgValue =
      *static_cast<const oberon::ast::StringLit*>(msgDecl.value);
  CHECK(msgValue.value == "hi");

  REQUIRE(features.body.size() >= 3);
  const auto& rAssign =
      *static_cast<const oberon::ast::AssignStmt*>(features.body[2]);
  const auto& rValue = *static_cast<const oberon::ast::RealLit*>(rAssign.value);
  CHECK(rValue.value == 150.0);

  // hello.mod, read back field by field.
  const std::string helloText =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/hello.mod");
  const cursiv::ParseResult result =
      language.language.parser->parse(helloText, cursiv::kNoCancel);
  const auto& module = *static_cast<const oberon::ast::Module*>(result.value);
  CHECK(module.name == "Hello");
  CHECK(module.endName == "Hello");
  REQUIRE(module.imports.size() == 2);
  CHECK(module.imports[0]->name == "Oberon");
  CHECK(module.imports[0]->actual.empty());
  CHECK(module.imports[1]->name == "Texts");
  REQUIRE(module.decls.size() == 2);

  REQUIRE(module.decls[0]->type == &cursiv::kAstTypeTag<oberon::ast::VarDecl>);

  REQUIRE(module.decls[1]->type == &cursiv::kAstTypeTag<oberon::ast::ProcDecl>);
  const auto& world =
      *static_cast<const oberon::ast::ProcDecl*>(module.decls[1]);
  CHECK(world.name == "World*");
  REQUIRE(world.params == nullptr);
  // A `;` before END leaves an empty statement behind it.
  REQUIRE(world.body.size() == 4);
  REQUIRE(world.body[3]->type == &cursiv::kAstTypeTag<oberon::ast::EmptyStmt>);

  const auto& call0 = *static_cast<const oberon::ast::ExprStmt*>(world.body[0]);
  REQUIRE(call0.value->type == &cursiv::kAstTypeTag<oberon::ast::ApplyExpr>);
  const auto& write = *static_cast<const oberon::ast::ApplyExpr*>(call0.value);
  REQUIRE(write.operand->type == &cursiv::kAstTypeTag<oberon::ast::NameExpr>);
  const auto& writeCallee =
      *static_cast<const oberon::ast::NameExpr*>(write.operand);
  CHECK(writeCallee.name == "Texts.WriteString");
  REQUIRE(write.args.size() == 2);
  REQUIRE(write.args[1]->type == &cursiv::kAstTypeTag<oberon::ast::StringLit>);
  const auto& greeting =
      *static_cast<const oberon::ast::StringLit*>(write.args[1]);
  CHECK(greeting.value == "Hello World!");

  REQUIRE(module.body.size() == 2);
  const auto& open = *static_cast<const oberon::ast::ExprStmt*>(module.body[0]);
  const auto& openCall =
      *static_cast<const oberon::ast::ApplyExpr*>(open.value);
  const auto& openCallee =
      *static_cast<const oberon::ast::NameExpr*>(openCall.operand);
  CHECK(openCallee.name == "Texts.OpenWriter");

  // An empty statement is a statement, an empty CASE arm an arm: `BEGIN END`
  // holds one, a module with no BEGIN holds none.
  const auto parse = [&](const char* text) {
    return language.language.parser->parse(text, cursiv::kNoCancel);
  };
  const cursiv::ParseResult bare = parse("MODULE M; END M.");
  const cursiv::ParseResult empty = parse("MODULE M; BEGIN END M.");
  const cursiv::ParseResult arms =
      parse("MODULE M; BEGIN CASE x OF | 1: END END M.");
  const auto* const bareModule = bare.valueAs<oberon::ast::Module>();
  const auto* const emptyModule = empty.valueAs<oberon::ast::Module>();
  const auto* const armsModule = arms.valueAs<oberon::ast::Module>();
  REQUIRE(bareModule != nullptr);
  REQUIRE(emptyModule != nullptr);
  REQUIRE(armsModule != nullptr);
  CHECK(bareModule->body.empty());
  REQUIRE(emptyModule->body.size() == 1);
  REQUIRE(emptyModule->body[0]->type ==
          &cursiv::kAstTypeTag<oberon::ast::EmptyStmt>);
  REQUIRE(armsModule->body.size() == 1);
  REQUIRE(armsModule->body[0]->type ==
          &cursiv::kAstTypeTag<oberon::ast::CaseStmt>);
  const auto& caseStmt =
      *static_cast<const oberon::ast::CaseStmt*>(armsModule->body[0]);
  REQUIRE(caseStmt.arms.size() == 2);
  CHECK(caseStmt.arms[0]->labels.empty());
  CHECK(caseStmt.arms[1]->labels.size() == 1);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("oberon_grammar_test");
}
