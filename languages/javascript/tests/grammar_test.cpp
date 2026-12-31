// The smoke test of the language: parse every file under example/, the way a
// workspace would build one.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "javascript/CoreServices.hpp"
#include "javascript/ast.hpp"
#include "label_cases.hpp"
#include "native_followup_cases.hpp"

namespace {

void yield_context(const javascript::JavaScriptCoreServices& services) {
  namespace ast = javascript::ast;
  struct Case {
    const char* text;
    int bare, argument, delegate;
  };
  constexpr Case cases[] = {
      {"switch(yield){}", 0, 0, 0},
      {"function* yield(){} async function await(){}", 0, 0, 0},
      {"function* f(){let g=function yield(){};} async function h(){let "
       "g=function await(){};}",
       0, 0, 0},
      {"function* f(){switch(yield){} yield +1; yield* xs;}", 1, 1, 1},
      {"function* f(){function g(){switch(yield){}} let h=()=>yield; yield;}",
       1, 0, 0},
      {"let o={*[yield](){yield;}, async *m(){yield* xs;}};", 1, 0, 1},
      {"class C{*m(){yield;} async *n(){yield 1;}}", 1, 1, 0},
      {"function* f(){let g=(x=function*(){yield;})=>0;}", 1, 0, 0},
      {"function* f(){let {x=yield}=o; let a={yield:yield};}", 2, 0, 0},
  };
  for (const auto& [text, bare, argument, delegate] : cases) {
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, text, text);

    CHECK(cursiv::test::validationHelper(services, std::string(text))
              .diagnostics.empty());
    int b = 0, a = 0, d = 0;
    for (const auto* node : result.nodes())
      if (const auto* y = cursiv::ast_cast<ast::YieldExpr>(node)) {
        b += !y->argument;
        a += y->argument && !y->delegate;
        d += y->argument && y->delegate;
      }
    CHECK(b == bare);
    CHECK(a == argument);
    CHECK(d == delegate);
  }
  for (const char* text :
       {"yield 1;", "function* f(){let o={yield};}",
        "function* f(){(yield)=>0;}", "function* f(){(x=yield)=>0;}",
        "let f=function* yield(){};", "function* yield(){'use strict';}"}) {
    CHECK(!cursiv::test::validationHelper(services, std::string(text))
               .diagnostics.empty());
  }
}

void modern_syntax(const cursiv::Parser& parser) {
  const std::string text = R"js(
let x = 1; x &&= 2; x ||= 3; x ??= 4;
const meta = import.meta.url;
const data = import("data.json", {with: {type: "json"}},);
import a from "a.json" with {type: "json",};
import "b.json" with {"type": "json"};
export {a} from "a.json" with {type: "json"};
export * from "b.json" with {type: "json"};
)js";
  const auto result = cursiv::test::expectCleanParse(parser, text);

  unsigned logical = 0, meta = 0, dynamic = 0, attributes = 0;
  for (const auto* node : result.nodes()) {
    if (const auto* assignment =
            cursiv::ast_cast<javascript::ast::AssignExpr>(node))
      logical += assignment->op == "&&=" || assignment->op == "||=" ||
                 assignment->op ==
                     "?"
                     "?=";
    if (const auto* value =
            cursiv::ast_cast<javascript::ast::ImportMetaExpr>(node)) {
      const auto* property =
          cursiv::ast_cast<javascript::ast::Ident>(value->property);
      meta += property && property->name == "meta";
    }
    if (const auto* call =
            cursiv::ast_cast<javascript::ast::ImportCallExpr>(node))
      dynamic += call->source &&
                 cursiv::ast_cast<javascript::ast::ObjectLit>(call->options);
    if (const auto* attribute =
            cursiv::ast_cast<javascript::ast::ImportAttribute>(node))
      attributes +=
          (attribute->key == "type" || attribute->key == "\"type\"") &&
          attribute->value == "\"json\"";
  }
  CHECK(logical == 3);
  CHECK(meta == 1);
  CHECK(dynamic == 1);
  CHECK(attributes == 4);

  const std::string unicode =
      "const\u00A0a = 1;\uFEFFconst b = 2; // comment\u2028const c = 3;\n"
      "<!-- comment\nconst d = 4;\n--> comment\n"
      "const \u2118 = 5; const a\u093E = 6; const a\u200C = 7;"
      "const \u1885 = 8; const \u1886 = 9; const a\u30FB = 10;"
      "const continued = \"a\\\r\nb\";";
  const auto trivia = cursiv::test::expectCleanParse(parser, unicode);
  const auto* program = trivia.valueAs<javascript::ast::Program>();

  REQUIRE(program);
  CHECK(program->body.size() == 11);

  // A trailing comma follows an attribute.
  CHECK(!parser.parse("import a from 'a' with {,};", cursiv::kNoCancel)
             .diagnostics.empty());
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<javascript::JavaScriptCoreServices,
                               javascript::JavaScriptSharedCoreServices,
                               javascript::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "const a=[1,,2,]; const b=[,,]; const c=1.; const t=`a\\`b`;");

    bool a = false, b = false;
    for (const auto* node : audit_result.nodes())
      if (const auto* ar = cursiv::ast_cast<javascript::ast::ArrayLit>(node)) {
        a = a || (ar->elements.size() == 3 && ar->elements[0]->value &&
                  !ar->elements[1]->value && ar->elements[2]->value);
        b = b || (ar->elements.size() == 2 && !ar->elements[0]->value &&
                  !ar->elements[1]->value);
      }
    REQUIRE(a);
    CHECK(b);
  }

  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.path().extension() == ".js") files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<javascript::JavaScriptCoreServices,
                             javascript::JavaScriptSharedCoreServices,
                             javascript::install_core_module>();
  yield_context(language.language);
  modern_syntax(*language.language.parser);
  javascript_native_followup::run(language);
  javascript_label_cases::run(language.language);

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    // The upstream legacy sample contains an unguarded XML CDATA opener;
    // V8 rejects it as JavaScript. Keep the source as a negative example.
    if (path.filename() == "Outdated.js") {
      const auto refused =
          language.language.parser->parse(text, cursiv::kNoCancel);
      CHECK(!refused.accepted || refused.cst().recovered() ||
            !refused.diagnostics.empty());
      continue;
    }
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<javascript::ast::Program>();
    CHECK(root != nullptr);
  }

  // ECMAScript's table: `**` right-associative, its left operand tighter
  // than a full unary (`-a ** b` is a SyntaxError); `??` reaches down to the
  // bitwise-OR level on either side but never mixes with `&&`/`||` without
  // parentheses (a SyntaxError either way round).
  //
  // `parseExpr` writes the full source (with the appended ";\n") into the
  // caller's `text`, which must outlive every read of the returned result:
  // the AST holds string_view fields into it, not copies.
  const auto parseExpr = [&](const std::string& src, std::string& text) {
    text = src + ";\n";
    return cursiv::test::expectCleanParse(*language.language.parser, text, src);
  };
  const auto isBinary = [](const cursiv::AstNode* n) {
    return n->type == &cursiv::kAstTypeTag<javascript::ast::BinaryExpr>;
  };
  const auto topBinary = [](const cursiv::ParseResult& result) {
    const auto* const program = result.valueAs<javascript::ast::Program>();
    const auto* const stmt =
        static_cast<const javascript::ast::ExprStmt*>(program->body[0]);
    return static_cast<const javascript::ast::BinaryExpr*>(stmt->expression);
  };
  {
    std::string text;
    const cursiv::ParseResult result = parseExpr("2 ** 3 ** 2", text);
    REQUIRE(result.value);
    const javascript::ast::BinaryExpr* const bin = topBinary(result);
    CHECK(bin->op == "**");
    REQUIRE(!isBinary(bin->left));
    CHECK(isBinary(bin->right));
  }
  {
    const auto result =
        language.language.parser->parse("-2 ** 2;\n", cursiv::kNoCancel);
    CHECK(result.cst().recovered() || !result.diagnostics.empty());
  }
  {
    std::string text;
    const cursiv::ParseResult result = parseExpr("a | b ?? c", text);
    REQUIRE(result.value);
    const javascript::ast::BinaryExpr* const bin = topBinary(result);
    CHECK(bin->op == "??");
    REQUIRE(isBinary(bin->left));
    CHECK(!isBinary(bin->right));
  }
  {
    std::string text;
    const cursiv::ParseResult result = parseExpr("a ?? b | c", text);
    REQUIRE(result.value);
    const javascript::ast::BinaryExpr* const bin = topBinary(result);
    CHECK(bin->op == "??");
    REQUIRE(!isBinary(bin->left));
    CHECK(isBinary(bin->right));
  }
  {
    std::string text;
    const cursiv::ParseResult result = parseExpr("a | b ?? c | d", text);
    REQUIRE(result.value);
    const javascript::ast::BinaryExpr* const bin = topBinary(result);
    CHECK(bin->op == "??");
    REQUIRE(isBinary(bin->left));
    CHECK(isBinary(bin->right));
  }
  {
    std::string text;
    const cursiv::ParseResult result = parseExpr("a ?? b ?? c", text);
    REQUIRE(result.value);
    const javascript::ast::BinaryExpr* const bin = topBinary(result);
    CHECK(bin->op == "??");
    REQUIRE(isBinary(bin->left));
    REQUIRE(!isBinary(bin->right));
    const javascript::ast::BinaryExpr* const left =
        static_cast<const javascript::ast::BinaryExpr*>(bin->left);
    CHECK(left->op == "??");
  }
  // Two divisions, not a regular expression.
  {
    std::string text;
    const cursiv::ParseResult result = parseExpr("a / b / c", text);
    REQUIRE(result.value);
    const javascript::ast::BinaryExpr* const bin = topBinary(result);
    REQUIRE(isBinary(bin));
    CHECK(bin->op == "/");
    CHECK(isBinary(bin->left));
    CHECK(!isBinary(bin->right));
  }
  {
    const auto result =
        language.language.parser->parse("a ?? b || c;\n", cursiv::kNoCancel);
    CHECK(result.cst().recovered() || !result.diagnostics.empty());
  }
  {
    const auto result =
        language.language.parser->parse("a || b ?? c;\n", cursiv::kNoCancel);
    CHECK(result.cst().recovered() || !result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("javascript_grammar_test");
}
