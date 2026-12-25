// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a TranslationUnit at the root.
// Two documents' values are also read back, so a converter that silently
// drops or mis-converts a value would still fail this test.

#include <filesystem>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "glsl/CoreServices.hpp"
#include "glsl/Directives.hpp"
#include "glsl/ast.hpp"
#include "initializer_cases.hpp"
#include "native_regressions.hpp"

namespace {

namespace fs = std::filesystem;
namespace ast = glsl::ast;

bool has_glsl_extension(const fs::path& p) {
  const std::string ext = p.extension().string();
  return ext == ".glsl" || ext == ".vert" || ext == ".frag" || ext == ".geom";
}

ast::VarDeclStmt* find_var(const ast::TranslationUnit& unit,
                           std::string_view name) {
  for (ast::Item* const item : unit.items) {
    if (item == nullptr) continue;
    if (item->type == &cursiv::kAstTypeTag<ast::VarDeclStmt>) {
      auto* const decl = static_cast<ast::VarDeclStmt*>(item);
      for (const ast::InitDeclarator* const d : decl->declarators)
        if (d != nullptr && d->name == name) return decl;
    }
  }
  return nullptr;
}

// `GL_ARB_gpu_shader5.u2i.vert`: version, extension, and a qualified
// declaration read back field by field.
void check_u2i_values(const cursiv::ParseResult& result) {
  const auto& unit = *static_cast<const ast::TranslationUnit*>(result.value);
  REQUIRE(unit.items.size() >= 3);

  const auto* version = cursiv::ast_cast<ast::RawDirective>(unit.items[0]);
  const auto* extension = cursiv::ast_cast<ast::RawDirective>(unit.items[1]);
  REQUIRE(version);
  CHECK(glsl::read_directive(version->text).name == "version");
  CHECK(glsl::read_directive(version->text).arguments == "150");
  REQUIRE(extension);
  CHECK(glsl::read_directive(extension->text).arguments ==
        "GL_ARB_gpu_shader5 : require");

  const ast::VarDeclStmt* const u1 = find_var(unit, "u1");
  REQUIRE(u1 != nullptr);
  REQUIRE(u1->qualifier != nullptr);
  REQUIRE(u1->qualifier->clauses.size() == 1);
  CHECK(u1->qualifier->clauses[0]->name == "uniform");
  REQUIRE(u1->type != nullptr);
  CHECK(u1->type->name == "int");
}

// `max_vertices_0.geom`: a `layout(...)` clause with a named id and a value.
void check_max_vertices_values(const cursiv::ParseResult& result) {
  const auto& unit = *static_cast<const ast::TranslationUnit*>(result.value);
  for (ast::Item* const item : unit.items) {
    if (item == nullptr ||
        item->type != &cursiv::kAstTypeTag<ast::QualifierDeclStmt>)
      continue;
    const auto& decl = *static_cast<const ast::QualifierDeclStmt*>(item);
    if (decl.qualifier == nullptr) continue;
    for (const auto* clause : decl.qualifier->clauses)
      for (const ast::LayoutQualifierId* const id : clause->layout) {
        if (id != nullptr && id->name == "max_vertices" && id->value != nullptr)
          return;
      }
  }
  CHECK(!"layout(..., max_vertices = 0) did not read back");
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<glsl::GlslCoreServices,
                               glsl::GlslSharedCoreServices,
                               glsl::install_core_module>();
    for (const std::string_view source :
         {"#define FLAG\nvoid main() {}\n",
          "# define FLAG\n    void main() {}\n",
          "# /*comment*/ define /*name*/ FLAG\nvoid main() {}\n",
          "#define VALUE 1\nvoid main() {}\n",
          "#define FLAG \t\r\nvoid main() {}\r\n", "#define VALUE 1",
          "#define FLAG"}) {
      const auto result = cursiv::test::expectCleanParse(
          *audit_language.language.parser, source, source);

      const auto* unit = result.valueAs<ast::TranslationUnit>();
      const bool hasFunction = source.find("void") != std::string_view::npos;
      REQUIRE(unit);
      REQUIRE(unit->items.size() == (hasFunction ? 2 : 1));
      const auto* define = cursiv::ast_cast<ast::RawDirective>(unit->items[0]);
      REQUIRE(define);
      CHECK(glsl::read_directive(define->text).name == "define");
      REQUIRE(glsl::read_directive(define->text).arguments.find("FLAG") !=
                  std::string::npos ||
              glsl::read_directive(define->text).arguments.find("VALUE") !=
                  std::string::npos);
      CHECK(!hasFunction || cursiv::ast_cast<ast::FunctionDef>(unit->items[1]));
    }
  }

  const auto language = cursiv::createLanguage<glsl::GlslCoreServices,
                                               glsl::GlslSharedCoreServices,
                                               glsl::install_core_module>();

  glsl_native::run(language.language);
  glsl_initializers::run(language.language);

  int count = 0;
  for (const char* const dir :
       {CURSIV_EXAMPLE_DIR "/example", CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || !has_glsl_extension(entry.path()))
        continue;
      ++count;
      const fs::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<ast::TranslationUnit>();
      REQUIRE(root != nullptr);

      if (path.filename() == "GL_ARB_gpu_shader5.u2i.vert")
        check_u2i_values(result);
      if (path.filename() == "max_vertices_0.geom")
        check_max_vertices_values(result);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("glsl_grammar_test");
}
