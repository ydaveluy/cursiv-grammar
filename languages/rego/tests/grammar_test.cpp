// The grammar's end to end check: every document under example/ parses
// clean, with no recovery and no diagnostics, and builds a Document root.
// A second, inline document exercises the value converters -- string
// escapes, a raw string, a signed number, sets, else -- since a converter
// that silently yields the wrong value passes every structural check.

#include <filesystem>
#include <string>
#include <string_view>

#include "code_audit.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "native_followup.hpp"
#include "postfix_adjacency_cases.hpp"
#include "rego/CoreServices.hpp"
#include "rego/ast.hpp"

namespace {

namespace ast = rego::ast;

template <class T>
T* as(cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<T*>(n)
             : nullptr;
}

bool eq(std::string_view a, const char* b) { return a == std::string_view(b); }

// Every Rule/DefaultRule with this name among a document's statements.
ast::Rule* find_rule(ast::Document& doc, const char* name) {
  for (ast::Stmt* stmt : doc.statements) {
    if (ast::Rule* rule = as<ast::Rule>(stmt);
        rule != nullptr && eq(rule->name, name))
      return rule;
  }
  return nullptr;
}

ast::DefaultRule* find_default(ast::Document& doc, const char* name) {
  for (ast::Stmt* stmt : doc.statements) {
    if (ast::DefaultRule* rule = as<ast::DefaultRule>(stmt);
        rule != nullptr && eq(rule->name, name))
      return rule;
  }
  return nullptr;
}

void the_examples_parse() {
  namespace fs = std::filesystem;

  const auto language = cursiv::createLanguage<rego::RegoCoreServices,
                                               rego::RegoSharedCoreServices,
                                               rego::install_core_module>();

  rego_native_followup(language.language);
  postfix_adjacency_cases::run(language.language);

  int count = 0;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    const fs::path path = entry.path();

    const std::string text = cursiv::test::readFile(path.string());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<ast::Document>();
    REQUIRE(root != nullptr);
    ++count;
  }
  REQUIRE(count != 0);

  // Documents OPA refuses: the grammar refuses them too.
  int refused = 0;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_TEST_DIR "/invalid")) {
    const std::string text = cursiv::test::readFile(entry.path().string());
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    REQUIRE(!result.diagnostics.empty() ||
            code_audit::validate(language.language, text) != 0);
    ++refused;
  }
  REQUIRE(refused != 0);

  // Field readback: escapes, a raw string, a signed exponent number, sets,
  // an else clause, and a default rule -- all in one small document.
  const std::string text =
      "package example.test\n"
      "\n"
      "import data.foo as bar\n"
      "\n"
      "default allow = false\n"
      "\n"
      "msg = \"line1\\nline2\\ttab \\\"q\\\" \\u0041\"\n"
      "\n"
      "raw = `C:\\no\\escapes`\n"
      "\n"
      "n = -3.5e2\n"
      "\n"
      "empty_set = set()\n"
      "\n"
      "items = {1, 2, 3}\n"
      "\n"
      "result = true {\n"
      "    x := 1 + 2 * 3\n"
      "    x == 7\n"
      "} else = true {\n"
      "    true\n"
      "}\n";

  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  ast::Document* doc = as<ast::Document>(result.value);
  REQUIRE(doc != nullptr);

  REQUIRE(doc->statements.size() >= 8);

  ast::PackageDecl* pkg = as<ast::PackageDecl>(doc->statements[0]);
  REQUIRE(pkg != nullptr);
  REQUIRE(eq(pkg->path->name, "example"));
  REQUIRE(pkg->path->parts.size() == 1);
  REQUIRE(std::holds_alternative<std::string_view>(pkg->path->parts[0]));
  REQUIRE(eq(std::get<std::string_view>(pkg->path->parts[0]), "test"));

  ast::ImportDecl* imp = as<ast::ImportDecl>(doc->statements[1]);
  REQUIRE(imp != nullptr);
  REQUIRE(eq(imp->path->name, "data"));
  REQUIRE(imp->path->parts.size() == 1);
  REQUIRE(eq(std::get<std::string_view>(imp->path->parts[0]), "foo"));
  REQUIRE(imp->alias != nullptr);
  REQUIRE(eq(imp->alias->name, "bar"));

  ast::DefaultRule* allow = find_default(*doc, "allow");
  ast::ScalarTerm* allow_val =
      allow != nullptr ? as<ast::ScalarTerm>(allow->value) : nullptr;
  REQUIRE(allow_val != nullptr);
  REQUIRE(std::holds_alternative<bool>(allow_val->value));
  CHECK(std::get<bool>(allow_val->value) == false);

  ast::Rule* msg = find_rule(*doc, "msg");
  ast::ScalarTerm* msg_val =
      msg != nullptr ? as<ast::ScalarTerm>(msg->value) : nullptr;
  REQUIRE(msg_val != nullptr);
  REQUIRE(std::holds_alternative<std::string>(msg_val->value));
  REQUIRE(
      eq(std::get<std::string>(msg_val->value), "line1\nline2\ttab \"q\" A"));

  ast::Rule* raw = find_rule(*doc, "raw");
  ast::ScalarTerm* raw_val =
      raw != nullptr ? as<ast::ScalarTerm>(raw->value) : nullptr;
  REQUIRE(raw_val != nullptr);
  REQUIRE(std::holds_alternative<std::string>(raw_val->value));
  REQUIRE(eq(std::get<std::string>(raw_val->value), "C:\\no\\escapes"));

  ast::Rule* n = find_rule(*doc, "n");
  ast::ScalarTerm* n_val =
      n != nullptr ? as<ast::ScalarTerm>(n->value) : nullptr;
  REQUIRE(n_val != nullptr);
  REQUIRE(eq(n_val->sign, "-"));
  REQUIRE(std::holds_alternative<ast::NumberLiteral*>(n_val->value));
  CHECK(std::get<ast::NumberLiteral*>(n_val->value)->text == "3.5e2");

  ast::Rule* empty_set = find_rule(*doc, "empty_set");
  ast::SetLit* empty_set_val =
      empty_set != nullptr ? as<ast::SetLit>(empty_set->value) : nullptr;
  REQUIRE(empty_set_val != nullptr);
  CHECK(empty_set_val->items.empty());

  ast::Rule* items = find_rule(*doc, "items");
  ast::SetLit* items_val =
      items != nullptr ? as<ast::SetLit>(items->value) : nullptr;
  REQUIRE(items_val != nullptr);
  REQUIRE(items_val->items.size() == 3);

  ast::Rule* res = find_rule(*doc, "result");
  REQUIRE(res != nullptr);
  REQUIRE(res->bodies.size() == 2);
  REQUIRE(!res->bodies[0]->isElse);
  REQUIRE(res->bodies[0]->body->literals.size() == 2);
  REQUIRE(res->bodies[1]->isElse);
  ast::ScalarTerm* else_val = as<ast::ScalarTerm>(res->bodies[1]->elseValue);
  REQUIRE(else_val != nullptr);
  REQUIRE(std::holds_alternative<bool>(else_val->value));
  CHECK(std::get<bool>(else_val->value) == true);

  // `A` above only exercises the single-byte branch of the escape's
  // UTF-8 encoder; `é` (2 bytes) is the one no corpus document reaches.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/unicode_escape.rego");
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    ast::Document* udoc = as<ast::Document>(r.value);
    ast::Rule* greeting =
        udoc != nullptr ? find_rule(*udoc, "greeting") : nullptr;
    ast::ScalarTerm* greeting_val =
        greeting != nullptr ? as<ast::ScalarTerm>(greeting->value) : nullptr;
    REQUIRE(greeting_val != nullptr);
    REQUIRE(std::holds_alternative<std::string>(greeting_val->value));
    CHECK(eq(std::get<std::string>(greeting_val->value), "Caf\xc3\xa9 A"));
  }

  // OPA reads a keyword after a `.` as a segment of the ref.
  {
    const std::string text = "x = input.not.true\n";
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    ast::Document* kdoc = as<ast::Document>(r.value);
    ast::Rule* x = kdoc != nullptr ? find_rule(*kdoc, "x") : nullptr;
    ast::AccessExpr* last =
        x != nullptr ? as<ast::AccessExpr>(x->value) : nullptr;
    ast::AccessExpr* first =
        last != nullptr ? as<ast::AccessExpr>(last->target) : nullptr;
    ast::Ref* base = first != nullptr ? as<ast::Ref>(first->target) : nullptr;

    REQUIRE(base);
    CHECK(base->name == "input");
    REQUIRE(first);
    REQUIRE(last);
    REQUIRE(first->parts.size() == 1);
    REQUIRE(last->parts.size() == 1);
    CHECK(std::get<std::string_view>(first->parts[0]) == "not");
    CHECK(std::get<std::string_view>(last->parts[0]) == "true");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  code_audit::run();
  return cursiv::test::report("rego_grammar_test");
}
