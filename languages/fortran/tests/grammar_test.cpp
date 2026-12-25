// The smoke test of the language: parse every file under example/, the way a
// workspace would build one.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "fortran/CoreServices.hpp"
#include "fortran/ast.hpp"
#include "port_audit_cases.hpp"
#include "source_form.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<fortran::FortranCoreServices,
                               fortran::FortranSharedCoreServices,
                               fortran::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "program p\nreal(kind=8) :: x\ndo i=1,2\n10 x=1\nend do\n20 "
        "format(I5,F5.2)\nend program p\n");

    bool label = false, kind = false, format = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* s = cursiv::ast_cast<fortran::ast::LabelledStmt>(node))
        label = s->label == "10" && s->statement;
      if (const auto* t = cursiv::ast_cast<fortran::ast::TypeSpec>(node))
        kind = kind ||
               (t->parameters.size() == 1 && t->parameters[0]->name == "kind" &&
                t->parameters[0]->value);
      if (const auto* t = cursiv::ast_cast<fortran::ast::FormatToken>(node))
        format = format || (t->parts.size() == 3 &&
                            std::get<std::string>(t->parts[0]) == "I5" &&
                            std::get<std::string>(t->parts[1]) == "," &&
                            std::get<std::string>(t->parts[2]) == "F5.2");
    }
    REQUIRE(label);
    REQUIRE(kind);
    CHECK(format);
  }

  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".f90")
        files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<fortran::FortranCoreServices,
                             fortran::FortranSharedCoreServices,
                             fortran::install_core_module>();
  port_audit::run(*language.language.parser);
  fortran_source::run(language.language);

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<fortran::ast::Model>();
    CHECK(root != nullptr);
  }

  // Precedence: a defined-unary operator binds tighter than `**`; a plain
  // sign and `.NOT.` bind looser than `**`/`*`/relational -- three separate
  // steps, not one shared prefix (ISO/IEC 1539:1991 7.2).
  {
    const struct {
      const char* text;
      const char* topOp;
      bool topIsUnary;
    } kPrecedence[] = {
        {"x = -a**2", "-", true},
        {"y = .not. p == q", ".not.", true},
    };
    for (const auto& probe : kPrecedence) {
      const std::string src = std::string(probe.text) + "\nend\n";
      const cursiv::ParseResult result =
          cursiv::test::expectCleanParse(*language.language.parser, src);

      const auto& model = *result.valueAs<fortran::ast::Model>();
      REQUIRE(!model.units.empty());
      const auto& unit =
          *static_cast<const fortran::ast::MainProgramUnit*>(model.units[0]);
      REQUIRE(unit.type == &cursiv::kAstTypeTag<fortran::ast::MainProgramUnit>);
      REQUIRE(!unit.body.empty());
      const auto& stmt =
          *static_cast<const fortran::ast::AssignStmt*>(unit.body[0]);
      REQUIRE(stmt.type == &cursiv::kAstTypeTag<fortran::ast::AssignStmt>);
      if (probe.topIsUnary) {
        REQUIRE(stmt.value->type ==
                &cursiv::kAstTypeTag<fortran::ast::UnaryExpr>);
        const auto& top =
            *static_cast<const fortran::ast::UnaryExpr*>(stmt.value);
        CHECK(top.op == probe.topOp);
        REQUIRE(top.operand->type ==
                &cursiv::kAstTypeTag<fortran::ast::BinaryExpr>);
      }
    }
  }

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "recursive integer function f()\n"
        "type t\nsequence\nprivate\ninteger :: n\nend type t\n"
        "f=1\nend function f\n");
    const fortran::ast::FunctionUnit* function = nullptr;
    const fortran::ast::DerivedTypeDecl* type = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* value =
              cursiv::ast_cast<fortran::ast::FunctionUnit>(node))
        function = value;
      if (const auto* value =
              cursiv::ast_cast<fortran::ast::DerivedTypeDecl>(node))
        type = value;
    }

    REQUIRE(function);
    REQUIRE(type);
    REQUIRE(function->qualifiers.size() == 1);
    CHECK(function->qualifiers[0] == "recursive");
    REQUIRE(function->returnType);
    REQUIRE(type->attributes.size() == 2);
    CHECK(type->attributes[0] == "sequence");
    CHECK(type->attributes[1] == "private");
    CHECK(type->components.size() == 1);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("fortran_grammar_test");
}
