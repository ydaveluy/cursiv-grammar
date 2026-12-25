#include "attribute_cases.hpp"
#include "attribute_tokens.hpp"
#include "audit_regressions.hpp"
// The smoke test of the language: every file in example/ and tests/ parses
// without recovery and builds a TranslationUnit.

#include <filesystem>
#include <string>

#include "c/CoreServices.hpp"
#include "c/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<c::CCoreServices, c::CSharedCoreServices,
                             c::install_core_module>();
  c_attribute_tokens::run(*language.language.parser);

  c_attribute_cases::run(*language.language.parser);
  for (const auto source : {"double x = 0x1p0f;", "_Decimal32 x = 1.0df;"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const auto source : {"double x = 0x1p0df;", "double x = 0x.1p0DL;"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  int seen = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      const std::string ext = entry.path().extension().string();
      if (!entry.is_regular_file() || (ext != ".c" && ext != ".h")) continue;
      ++seen;

      const std::string text = cursiv::test::readFile(entry.path().string());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      for (const auto* node : result.nodes()) {
        REQUIRE(node->cstNodeId < result.cst().size());
        CHECK(!node->parent ||
              result.cst().contains(node->parent->cstNodeId, node->cstNodeId));
      }

      const auto* const root = result.valueAs<c::ast::TranslationUnit>();
      CHECK(root != nullptr);
    }
  }
  REQUIRE(seen != 0);

  // The parser retains the unresolved shape; runtime typedef scope selects its
  // meaning.
  const auto want_ambiguous_stmt = [&](const std::string& text,
                                       std::string_view label) {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, std::string(label));

    const auto* const tu =
        cursiv::ast_cast<c::ast::TranslationUnit>(result.value);
    REQUIRE(tu != nullptr);
    REQUIRE(!tu->items.empty());
    const auto* const fn =
        cursiv::ast_cast<c::ast::FunctionDef>(tu->items[tu->items.size() - 1]);
    REQUIRE(fn != nullptr);
    REQUIRE(fn->body != nullptr);
    REQUIRE(fn->body->items.size() == 1);
    CHECK(cursiv::ast_cast<c::ast::AmbiguousStmt>(fn->body->items[0]) !=
          nullptr);
  };
  want_ambiguous_stmt("void g(void) { f(x); }\n", "f(x), no typedef");
  want_ambiguous_stmt("typedef int T;\nvoid g(void) { T(x); }\n",
                      "T(x), T typedef'd");
  want_ambiguous_stmt("typedef int T;\nvoid g(void) { T * x; }\n",
                      "T * x, T typedef'd");
  want_ambiguous_stmt("void g(void) { f * x; }\n", "f * x, no typedef");

  // Everything else a name can open stays a declaration: only the two
  // minimal shapes above are held back.
  const auto want_declaration = [&](const std::string& text,
                                    std::string_view label) {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, std::string(label));

    const auto* const tu =
        cursiv::ast_cast<c::ast::TranslationUnit>(result.value);
    REQUIRE(tu != nullptr);
    REQUIRE(!tu->items.empty());
    const auto* const fn =
        cursiv::ast_cast<c::ast::FunctionDef>(tu->items[tu->items.size() - 1]);
    REQUIRE(fn != nullptr);
    REQUIRE(fn->body != nullptr);
    REQUIRE(fn->body->items.size() == 1);
    CHECK(cursiv::ast_cast<c::ast::Declaration>(fn->body->items[0]) != nullptr);
  };
  want_declaration("void g(void) { T x; }\n", "T x");
  want_declaration("void g(void) { T * x = y; }\n", "T * x = y");

  for (const std::string source : {"static auto x = 3.5; const auto p = &x;",
                                   "auto missing;", "auto *pointer = 0;"}) {
    const bool invalid = source.starts_with("auto");
    auto document = language.shared->documentFactory->fromString(
        source, "file:///inference.c", cursiv::kNoCancel);
    const auto* unit = document->parseResult.valueAs<c::ast::TranslationUnit>();
    const auto* declaration =
        unit && !unit->items.empty()
            ? cursiv::ast_cast<c::ast::Declaration>(unit->items[0])
            : nullptr;
    REQUIRE(document->parseResult.accepted);
    REQUIRE(!document->parseResult.cst().recovered());
    CHECK(document->parseResult.diagnostics.empty());
    REQUIRE(declaration);
    REQUIRE(declaration->specifiers);
    REQUIRE(declaration->specifiers->inferred);
    CHECK(declaration->specifiers->types.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    bool inference_error = false;
    for (const auto& diagnostic : diagnostics)
      inference_error |= diagnostic.code && *diagnostic.code == "c.inference";
    CHECK(inference_error == invalid);
    CHECK(invalid || diagnostics.empty());
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "int renamed __asm__(\"native_\" \"name\") = 2; "
        "int function(int x) asm(\"native_function\"); "
        "struct Point { int x,y; }; struct Point p = {y: 2, x: 1}; "
        "int a[3] = {[1] 4, [2] = 5};");

    unsigned labels = 0, colon = 0, omitted = 0;
    bool pieces = false;
    for (const auto* node : result.nodes()) {
      if (const auto* item = cursiv::ast_cast<c::ast::InitDeclarator>(node)) {
        labels += !item->assemblerNameParts.empty();
        pieces |= item->assemblerNameParts.size() == 2 &&
                  item->assemblerNameParts[0] == "\"native_\"" &&
                  item->assemblerNameParts[1] == "\"name\"";
      }
      if (const auto* item = cursiv::ast_cast<c::ast::DesignatedInit>(node)) {
        colon += item->obsoleteColon;
        omitted += item->omittedEquals;
        REQUIRE(item->designators.size() == 1);
        REQUIRE(item->value);
      }
    }
    CHECK(labels == 2);
    REQUIRE(pieces);
    CHECK(colon == 2);
    CHECK(omitted == 1);
  }

  for (const char* qualifiers :
       {"const static volatile", "static const volatile",
        "const volatile static"}) {
    const std::string source =
        "void f(int a[" + std::string(qualifiers) + " 3]);";
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const c::ast::ArraySuffix* array = nullptr;
    for (const auto* node : parsed.nodes())
      if (const auto* value = cursiv::ast_cast<c::ast::ArraySuffix>(node))
        array = value;

    REQUIRE(array);
    REQUIRE(array->isStatic);
    REQUIRE(array->qualifiers.size() == 2);
    CHECK(array->qualifiers[0] == "const");
    CHECK(array->qualifiers[1] == "volatile");
    CHECK(array->size);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("c_grammar_test");
}
