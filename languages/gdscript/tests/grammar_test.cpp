// The smoke test of the language: every document in example/ parses clean,
// and a few field reads confirm the converters do not silently swallow a
// value.

#include <filesystem>
#include <string>
#include <vector>

#include "code_audit.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "gdscript/CoreServices.hpp"
#include "gdscript/ast.hpp"
#include "pattern_rest_cases.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<gdscript::GdscriptCoreServices,
                               gdscript::GdscriptSharedCoreServices,
                               gdscript::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "func f():\n    var x: int = 1\n    var y := 2\n");

    bool typed = false, inferred = false;
    for (const auto* node : audit_result.nodes())
      if (const auto* local =
              cursiv::ast_cast<gdscript::ast::LocalVarDecl>(node)) {
        typed = typed || (local->name == "x" && local->typeHint == "int" &&
                          !local->isInferred);
        inferred = inferred || (local->name == "y" && local->isInferred);
      }
    REQUIRE(typed);
    CHECK(inferred);
  }

  const auto language =
      cursiv::createLanguage<gdscript::GdscriptCoreServices,
                             gdscript::GdscriptSharedCoreServices,
                             gdscript::install_core_module>();
  for (const char* source :
       {"enum E { A, B, }\n", "func _init().(a,):\n    pass\n"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source);
  }
  for (const char* source :
       {"enum E { , }\n", "func _init().(,):\n    pass\n"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  gdscript_pattern_rest::run(language.language);
  // Blank and comment lines before the first declaration keep the level; an
  // indented declaration does not.
  for (const char* source :
       {"   # c\nvar x = 1\n", "\n\n# a\n  # b\n\n\t# c\nvar x = 1\n"}) {
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  for (const char* source : {"  var x = 1\n", "var x = 1\n  var y = 2\n"}) {
    CHECK(!cursiv::test::validationHelper(language.language, source)
               .diagnostics.empty());
  }

  int checked = 0;
  // `custom_features.gd` lives beside this test, not in the corpus: it is
  // written here for the constructs the five upstream documents never reach.
  std::vector<std::filesystem::path> docs;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& e : std::filesystem::directory_iterator(dir))
      docs.push_back(e.path());

  for (const auto& entry : docs) {
    if (!std::filesystem::is_regular_file(entry) || entry.extension() != ".gd")
      continue;
    ++checked;

    // The text must outlive every read of the tree: every string_view in
    // the AST points into it.
    const std::string text = cursiv::test::readFile(entry.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.filename().string());

    CHECK(cursiv::ast_cast<gdscript::ast::Program>(result.value) != nullptr);
  }
  REQUIRE(checked != 0);

  // Field reads: a converter that silently refuses would still leave the
  // structural shape intact, so read a few actual values back out.
  {
    const std::string text = cursiv::test::readFile(
        (std::filesystem::path(CURSIV_EXAMPLE_DIR) / "issue2422_expr_order.gd")
            .string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const program =
        cursiv::ast_cast<gdscript::ast::Program>(result.value);
    REQUIRE(program != nullptr);
    REQUIRE(!program->body.empty());
    REQUIRE(cursiv::ast_cast<gdscript::ast::Inheritance>(program->body[0]));
    CHECK(
        cursiv::ast_cast<gdscript::ast::Inheritance>(program->body[0])->base ==
        "Object");
    REQUIRE(program->body.size() == 2);
    const auto* const f =
        cursiv::ast_cast<gdscript::ast::MethodDecl>(program->body[1]);
    REQUIRE(f != nullptr);
    CHECK(f->name == "f");
    CHECK(!f->body.empty());
  }

  {
    const std::string text = cursiv::test::readFile(
        (std::filesystem::path(CURSIV_TEST_DIR) / "custom_features.gd")
            .string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const program =
        cursiv::ast_cast<gdscript::ast::Program>(result.value);
    REQUIRE(program != nullptr);
    bool sawTool = false, sawSignal = false, sawConst = false;
    for (const gdscript::ast::TopLevelDecl* const decl : program->body) {
      if (cursiv::ast_cast<gdscript::ast::ToolDecl>(decl) != nullptr)
        sawTool = true;
      if (const auto* const sig =
              cursiv::ast_cast<gdscript::ast::SignalDecl>(decl);
          sig != nullptr && sig->name == "hit" && sig->params.size() == 2)
        sawSignal = true;
      if (const auto* const c =
              cursiv::ast_cast<gdscript::ast::ConstDecl>(decl);
          c != nullptr && c->name == "MAX_SPEED" && c->typeHint == "int")
        sawConst = true;
    }
    REQUIRE(sawTool);
    REQUIRE(sawSignal);
    CHECK(sawConst);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  code_audit::run();
  the_examples_parse();
  return cursiv::test::report("gdscript_grammar_test");
}
