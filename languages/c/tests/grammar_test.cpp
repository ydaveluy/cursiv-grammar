#include "attribute_cases.hpp"
#include "attribute_tokens.hpp"
#include "audit_regressions.hpp"
// The smoke test of the language: every file in example/ and tests/ parses
// without recovery and builds a TranslationUnit.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "c/CoreServices.hpp"
#include "c/ast.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"

namespace {

int fail(const std::string& what) {
  std::fprintf(stderr, "c: %s\n", what.c_str());
  return 1;
}

}  // namespace

int main() {
  if (!audit_regressions::run()) return 1;
  const auto language =
      cursiv::createLanguage<c::CCoreServices, c::CSharedCoreServices,
                             c::install_core_module>();
  if (!c_attribute_tokens::run(*language.language.parser)) return 1;

  if (!c_attribute_cases::run(*language.language.parser)) return 1;
  for (const auto source : {"double x = 0x1p0f;", "_Decimal32 x = 1.0df;"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    if (!parsed.accepted || parsed.cst().recovered() ||
        !parsed.diagnostics.empty())
      return fail(source);
  }
  for (const auto source : {"double x = 0x1p0df;", "double x = 0x.1p0DL;"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    if (parsed.accepted && !parsed.cst().recovered() &&
        parsed.diagnostics.empty())
      return fail("decimal floating suffix on a hexadecimal literal");
  }
  int seen = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      const std::string ext = entry.path().extension().string();
      if (!entry.is_regular_file() || (ext != ".c" && ext != ".h")) continue;
      ++seen;
      std::ifstream file(entry.path());
      if (!file) return fail(entry.path().string() + ": not readable");
      const std::string text((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());

      const cursiv::ParseResult result =
          language.language.parser->parse(text, cursiv::kNoCancel);
      if (!result.accepted || !result.diagnostics.empty())
        return fail(entry.path().string() + ": does not parse clean");
      for (const auto* node : result.nodes()) {
        if (node->cstNodeId >= result.cst().size() ||
            (node->parent &&
             !result.cst().contains(node->parent->cstNodeId, node->cstNodeId)))
          return fail(entry.path().string() +
                      ": node outside its parent's CST span");
      }

      const cursiv::AstNode* const root = result.value;
      if (root == nullptr ||
          root->type != &cursiv::kAstTypeTag<c::ast::TranslationUnit>)
        return fail(entry.path().string() + ": built no translation unit");
    }
  if (seen == 0) return fail("no examples found");

  // The parser retains the unresolved shape; runtime typedef scope selects its
  // meaning.
  const auto want_ambiguous_stmt = [&](const std::string& text,
                                       std::string_view label) -> int {
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered())
      return fail(std::string(label) + ": does not parse clean");
    const auto* const tu =
        cursiv::ast_cast<c::ast::TranslationUnit>(result.value);
    if (tu == nullptr || tu->items.empty())
      return fail(std::string(label) + ": expected a top-level item");
    const auto* const fn =
        cursiv::ast_cast<c::ast::FunctionDef>(tu->items[tu->items.size() - 1]);
    if (fn == nullptr || fn->body == nullptr || fn->body->items.size() != 1)
      return fail(std::string(label) + ": expected one block item");
    if (cursiv::ast_cast<c::ast::AmbiguousStmt>(fn->body->items[0]) == nullptr)
      return fail(std::string(label) +
                  ": expected an unresolved declaration/expression shape");
    return 0;
  };
  if (int rc =
          want_ambiguous_stmt("void g(void) { f(x); }\n", "f(x), no typedef"))
    return rc;
  if (int rc = want_ambiguous_stmt("typedef int T;\nvoid g(void) { T(x); }\n",
                                   "T(x), T typedef'd"))
    return rc;
  if (int rc = want_ambiguous_stmt("typedef int T;\nvoid g(void) { T * x; }\n",
                                   "T * x, T typedef'd"))
    return rc;
  if (int rc =
          want_ambiguous_stmt("void g(void) { f * x; }\n", "f * x, no typedef"))
    return rc;

  // Everything else a name can open stays a declaration: only the two
  // minimal shapes above are held back.
  const auto want_declaration = [&](const std::string& text,
                                    std::string_view label) -> int {
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered())
      return fail(std::string(label) + ": does not parse clean");
    const auto* const tu =
        cursiv::ast_cast<c::ast::TranslationUnit>(result.value);
    if (tu == nullptr || tu->items.empty())
      return fail(std::string(label) + ": expected a top-level item");
    const auto* const fn =
        cursiv::ast_cast<c::ast::FunctionDef>(tu->items[tu->items.size() - 1]);
    if (fn == nullptr || fn->body == nullptr || fn->body->items.size() != 1)
      return fail(std::string(label) + ": expected one block item");
    if (cursiv::ast_cast<c::ast::Declaration>(fn->body->items[0]) == nullptr)
      return fail(std::string(label) +
                  ": expected a declaration, read something else");
    return 0;
  };
  if (int rc = want_declaration("void g(void) { T x; }\n", "T x")) return rc;
  if (int rc = want_declaration("void g(void) { T * x = y; }\n", "T * x = y"))
    return rc;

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
    if (!document->parseResult.accepted ||
        document->parseResult.cst().recovered() ||
        !document->parseResult.diagnostics.empty() || !declaration ||
        !declaration->specifiers || !declaration->specifiers->inferred ||
        !declaration->specifiers->types.empty())
      return fail("C23 inferred declaration lost its AST category");
    std::vector<cursiv::Diagnostic> diagnostics;
    language.language.documentValidator->validateDocument(
        *document, diagnostics, cursiv::kNoCancel);
    bool inference_error = false;
    for (const auto& diagnostic : diagnostics)
      inference_error |= diagnostic.code && *diagnostic.code == "c.inference";
    if (inference_error != invalid || (!invalid && !diagnostics.empty()))
      return fail("wrong C23 inference constraints");
  }

  {
    const auto result = language.language.parser->parse(
        "int renamed __asm__(\"native_\" \"name\") = 2; "
        "int function(int x) asm(\"native_function\"); "
        "struct Point { int x,y; }; struct Point p = {y: 2, x: 1}; "
        "int a[3] = {[1] 4, [2] = 5};",
        cursiv::kNoCancel);
    if (!result.accepted || result.cst().recovered() ||
        !result.diagnostics.empty())
      return fail("native GNU assembler name or obsolete initializer syntax");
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
        if (item->designators.size() != 1 || !item->value)
          return fail("GNU initializer designation lost its value");
      }
    }
    if (labels != 2 || !pieces || colon != 2 || omitted != 1)
      return fail("GNU assembler name or initializer style metadata lost");
  }

  std::printf("c: %d examples parse\n", seen);
  for (const char* qualifiers :
       {"const static volatile", "static const volatile",
        "const volatile static"}) {
    const std::string source =
        "void f(int a[" + std::string(qualifiers) + " 3]);";
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    const c::ast::ArraySuffix* array = nullptr;
    for (const auto* node : parsed.nodes())
      if (const auto* value = cursiv::ast_cast<c::ast::ArraySuffix>(node))
        array = value;
    if (!parsed.accepted || parsed.cst().recovered() ||
        !parsed.diagnostics.empty() || !array || !array->isStatic ||
        array->qualifiers.size() != 2 || array->qualifiers[0] != "const" ||
        array->qualifiers[1] != "volatile" || !array->size)
      return fail("array static and qualifiers retain all values");
  }

  return 0;
}
