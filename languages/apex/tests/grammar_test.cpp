// The grammar's smoke test: every document under example/ (the upstream
// corpus) parses clean, so do the documents of my own under tests/ that
// exercise constructs the corpus never reaches, and a few real field values
// read back correctly -- a converter that silently gave the wrong value
// would still pass a structural-only check.

#include <filesystem>
#include <string>

#include "apex/CoreServices.hpp"
#include "apex/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void check_clean(const cursiv::Parser& parser,
                 const std::filesystem::path& path, std::string* text_out) {
  const std::string text = cursiv::test::readFile(path.string());
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(parser, text, path.filename().string());

  REQUIRE(as<apex::ast::CompilationUnit>(result.value) != nullptr);
  if (text_out != nullptr) *text_out = text;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<apex::ApexCoreServices,
                                               apex::ApexSharedCoreServices,
                                               apex::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class C { Integer value = 8 >> 1 >> 1 < 5; }");
    const apex::ast::BinaryExpr* comparison = nullptr;
    for (const auto* node : result.nodes()) {
      if (const auto* binary = cursiv::ast_cast<apex::ast::BinaryExpr>(node);
          binary && binary->op == "<")
        comparison = binary;
    }
    const auto* shift =
        comparison ? cursiv::ast_cast<apex::ast::BinaryExpr>(comparison->left)
                   : nullptr;
    const auto* left =
        shift ? cursiv::ast_cast<apex::ast::BinaryExpr>(shift->left) : nullptr;

    REQUIRE(shift);
    CHECK(shift->op == ">>");
    REQUIRE(left);
    CHECK(left->op == ">>");
  }
  for (const char* op : {">>", ">>>", "<<"}) {
    const std::string source =
        std::string("class C { Integer value = 8 ") + op + " 1; }";
    cursiv::test::expectCleanParse(parser, source, source);
  }
  for (const char* op : {"> >", ">/* gap */>", ">> >", "< <"}) {
    const std::string source =
        std::string("class C { Integer value = 8 ") + op + " 1; }";
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  // Salesforce's native class syntax: exact equality, both query starters,
  // switch values/type bindings and DML access modes preserve their AST data.
  {
    const std::string source = R"(
class NativeForms {
  void f(Object input) {
    Boolean same = left === right;
    Object q = [SELECT Id FROM Account WHERE Name = 'square]quote\'x'];
    Object s = [FIND 'square]text' IN ALL FIELDS RETURNING Account(Id)];
    switch on input {
      when 1, 2 { System.debug('number'); }
      when Account account { System.debug(account.Id); }
      when else { }
    }
    insert as USER accounts;
    upsert as system accounts Account.External__c;
    merge master duplicate;
    Database.merge(master, duplicate);
  }
}
)";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    unsigned queries = 0, exact = 0, switches = 0, modes = 0, merges = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* q = cursiv::ast_cast<apex::ast::SoqlExpr>(node)) {
        REQUIRE(q->text.find("square]") != std::string_view::npos);
        CHECK(q->text.back() == ']');
        ++queries;
      }
      if (const auto* e = cursiv::ast_cast<apex::ast::BinaryExpr>(node);
          e && e->op == "===")
        ++exact;
      if (const auto* sw = cursiv::ast_cast<apex::ast::SwitchStmt>(node)) {
        REQUIRE(sw->cases.size() == 3);
        REQUIRE(sw->cases[0]->values.size() == 2);
        REQUIRE(sw->cases[1]->type);
        CHECK(sw->cases[1]->name == "account");
        REQUIRE(sw->cases[2]->isElse);
        REQUIRE(sw->cases[2]->body);
        ++switches;
      }
      if (const auto* d = cursiv::ast_cast<apex::ast::DmlExpr>(node)) {
        CHECK(d->op == "insert");
        CHECK(d->mode == "USER");
        REQUIRE(d->value);
        ++modes;
      }
      if (const auto* u = cursiv::ast_cast<apex::ast::UpsertExpr>(node)) {
        CHECK(u->mode == "system");
        REQUIRE(u->value);
        REQUIRE(u->field);
        ++modes;
      }
      if (const auto* m = cursiv::ast_cast<apex::ast::MergeExpr>(node)) {
        REQUIRE(m->master);
        REQUIRE(m->duplicates);
        CHECK(m->mode.empty());
        ++merges;
      }
    }
    CHECK(queries == 2);
    CHECK(exact == 1);
    CHECK(switches == 1);
    CHECK(modes == 2);
    CHECK(merges == 1);
  }
  for (const char* source : {"class C { Object f = x ? .field; }",
                             "class C { String f = 'line\nline'; }"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  int count = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".cls")
      continue;
    check_clean(parser, entry.path(), nullptr);
    ++count;
  }
  REQUIRE(count != 0);

  check_clean(parser,
              std::filesystem::path(CURSIV_TEST_DIR) / "PackageAndGenerics.cls",
              nullptr);

  // GrammarShowcase.cls, kept alive in this scope: every string_view in the
  // tree it builds points into `showcaseText`, so the text must outlive
  // every read of the parsed tree.
  std::string showcaseText;
  check_clean(parser,
              std::filesystem::path(CURSIV_TEST_DIR) / "GrammarShowcase.cls",
              &showcaseText);

  // Read real values back out of it: a converter that silently yields the
  // wrong value passes every structural check above.
  const cursiv::ParseResult showcaseResult =
      parser.parse(showcaseText, cursiv::kNoCancel);
  const auto* unit = as<apex::ast::CompilationUnit>(showcaseResult.value);
  REQUIRE(unit != nullptr);
  REQUIRE(unit->types.size() == 1);

  const auto* classDecl = as<apex::ast::ClassDecl>(unit->types[0]);
  REQUIRE(classDecl != nullptr);
  CHECK(classDecl->name == "GrammarShowcase");

  bool sawPublic = false, sawWithSharing = false;
  for (const std::string_view m : classDecl->modifiers) {
    if (m == "public") sawPublic = true;
    if (m == "with sharing") sawWithSharing = true;
  }
  REQUIRE(sawPublic);
  REQUIRE(sawWithSharing);

  const apex::ast::FieldDecl* valueField = nullptr;
  const apex::ast::MethodDecl* runMethod = nullptr;
  for (const apex::ast::Item* const member : classDecl->members) {
    if (const auto* field = as<apex::ast::FieldDecl>(member);
        field != nullptr && !field->declarators.empty() &&
        field->declarators[0]->name == "value")
      valueField = field;
    if (const auto* method = as<apex::ast::MethodDecl>(member);
        method != nullptr && method->name == "run")
      runMethod = method;
  }
  REQUIRE(valueField != nullptr);
  const auto* valueType = as<apex::ast::ClassTypeRef>(valueField->type);
  REQUIRE(valueType != nullptr);
  CHECK(valueType->name == "Integer");

  REQUIRE(runMethod != nullptr);
  REQUIRE(runMethod->params.size() == 1);
  CHECK(runMethod->params[0]->name == "obj");

  // `a ?? b ?? c` is left-associative: the outer `??`'s
  // left operand is itself a `??` BinaryExpr, not its right operand.
  REQUIRE(runMethod->body != nullptr);
  const apex::ast::Expr* chainedInit = nullptr;
  for (const apex::ast::Item* const item : runMethod->body->items) {
    const auto* decl = as<apex::ast::LocalVarDecl>(item);
    if (decl == nullptr) continue;
    for (const apex::ast::VarDeclarator* const d : decl->declarators)
      if (d->name == "chained") {
        const auto* init = as<apex::ast::ExprInit>(d->init);
        if (init != nullptr) chainedInit = init->value;
      }
  }
  const auto* outer = as<apex::ast::BinaryExpr>(chainedInit);
  REQUIRE(outer != nullptr);
  CHECK(outer->op == "??");
  const auto* outerLeft = as<apex::ast::BinaryExpr>(outer->left);
  REQUIRE(outerLeft != nullptr);
  CHECK(outerLeft->op == "??");

  // `-` is never part of a name, and a letter past ASCII is.
  const std::string minusText =
      "class A { Integer m(Integer a, Integer b) { Integer caf\u00e9 = a-b; "
      "return-1; } }";
  const cursiv::ParseResult minusResult =
      cursiv::test::expectCleanParse(parser, minusText);

  const auto* minusUnit = as<apex::ast::CompilationUnit>(minusResult.value);
  const auto* minusClass = minusUnit != nullptr && minusUnit->types.size() == 1
                               ? as<apex::ast::ClassDecl>(minusUnit->types[0])
                               : nullptr;
  const auto* minusMethod =
      minusClass != nullptr && minusClass->members.size() == 1
          ? as<apex::ast::MethodDecl>(minusClass->members[0])
          : nullptr;
  REQUIRE(minusMethod != nullptr);
  REQUIRE(minusMethod->body != nullptr);
  REQUIRE(minusMethod->body->items.size() == 2);
  const auto* minusDecl =
      as<apex::ast::LocalVarDecl>(minusMethod->body->items[0]);
  REQUIRE(minusDecl != nullptr);
  REQUIRE(minusDecl->declarators.size() == 1);
  CHECK(minusDecl->declarators[0]->name == "caf\u00e9");
  const auto* minusInit =
      as<apex::ast::ExprInit>(minusDecl->declarators[0]->init);
  const auto* minusBinary = minusInit != nullptr
                                ? as<apex::ast::BinaryExpr>(minusInit->value)
                                : nullptr;
  REQUIRE(minusBinary != nullptr);
  CHECK(minusBinary->op == "-");
  REQUIRE(as<apex::ast::Ident>(minusBinary->left) != nullptr);
  REQUIRE(as<apex::ast::Ident>(minusBinary->right) != nullptr);
  const auto* minusReturn =
      as<apex::ast::ReturnStmt>(minusMethod->body->items[1]);
  const auto* minusNegation =
      minusReturn != nullptr ? as<apex::ast::PrefixExpr>(minusReturn->value)
                             : nullptr;
  REQUIRE(minusNegation != nullptr);
  CHECK(minusNegation->op == "-");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("apex_grammar_test");
}
