#pragma once

#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "datalog/CoreServices.hpp"
#include "datalog/ast.hpp"

inline void datalog_regressions(const cursiv::CoreServices& services) {
  namespace ast = datalog::ast;
  {
    const auto r = cursiv::test::expectCleanParse(
        *services.parser,
        "p\t(\u00a0X1\t, -1, 01, 123456789012345678901234567890, true\r).");
    const auto* root = cursiv::ast_cast<ast::Program>(r.value);
    CHECK(root);
    const auto* statement =
        root && root->statements.size() == 1
            ? cursiv::ast_cast<ast::Assertion>(root->statements[0])
            : nullptr;
    const auto* atom =
        statement && statement->clause
            ? cursiv::ast_cast<ast::PredicateAtom>(statement->clause->head)
            : nullptr;
    CHECK(atom);
    if (atom) {
      CHECK(!atom->quoted);
      CHECK(atom->predicate == "p");
      CHECK(atom->args.size() == 5);
    }
    if (atom && atom->args.size() == 5) {
      const auto* variable = cursiv::ast_cast<ast::Variable>(atom->args[0]);
      const auto* negative = cursiv::ast_cast<ast::IntConstant>(atom->args[1]);
      const auto* symbol = cursiv::ast_cast<ast::AtomConstant>(atom->args[2]);
      const auto* large = cursiv::ast_cast<ast::IntConstant>(atom->args[3]);
      const auto* boolean = cursiv::ast_cast<ast::BoolConstant>(atom->args[4]);
      CHECK(variable);
      if (variable) {
        CHECK(variable->name == "X1");
        CHECK(variable->parent == atom);
      }
      CHECK(negative);
      if (negative) CHECK(negative->value == "-1");
      CHECK(symbol);
      if (symbol) CHECK(symbol->name == "01");
      CHECK(large);
      if (large) CHECK(large->value == "123456789012345678901234567890");
      CHECK(boolean);
      if (boolean) CHECK(boolean->value);
    }
  }
  for (const std::string source :
       {"true. false. 123.", "% native comment\np(a).",
        "p(X) :- X :- add(1,2)."}) {
    cursiv::test::expectCleanParse(*services.parser, source, source);
  }
  {
    const auto r =
        services.parser->parse("p(X) :- X :- add(1,2).", cursiv::kNoCancel);
    const auto* root = cursiv::ast_cast<ast::Program>(r.value);
    const auto* statement =
        root && root->statements.size() == 1
            ? cursiv::ast_cast<ast::Assertion>(root->statements[0])
            : nullptr;
    const auto* binding =
        statement && statement->clause && statement->clause->body.size() == 1
            ? cursiv::ast_cast<ast::ExternalLiteral>(statement->clause->body[0])
            : nullptr;
    CHECK(binding);
    if (binding) {
      CHECK(binding->external == "add");
      CHECK(binding->args.size() == 2);
      CHECK(binding->variable);
      if (binding->variable) {
        CHECK(binding->variable->name == "X");
        CHECK(binding->variable->parent == binding);
      }
    }
  }
  {
    const auto r = cursiv::test::expectCleanParse(*services.parser,
                                                  "\"a\\\"b\"(\"c\\\\d\").");
    const auto* root = cursiv::ast_cast<ast::Program>(r.value);
    const auto* statement =
        root && root->statements.size() == 1
            ? cursiv::ast_cast<ast::Assertion>(root->statements[0])
            : nullptr;
    const auto* atom =
        statement && statement->clause
            ? cursiv::ast_cast<ast::PredicateAtom>(statement->clause->head)
            : nullptr;
    const auto* string =
        atom && atom->args.size() == 1
            ? cursiv::ast_cast<ast::StringConstant>(atom->args[0])
            : nullptr;
    CHECK(atom);
    if (atom) {
      CHECK(atom->quoted);
      CHECK(atom->predicate == "a\"b");
    }
    CHECK(string);
    if (string) CHECK(string->value == "c\\d");
  }
  for (const std::string name : {"Ⅰ2", "Aª", "🄰"}) {
    const std::string source = "p(" + name + ").";
    const auto r =
        cursiv::test::expectCleanParse(*services.parser, source, source);
    const auto* root = cursiv::ast_cast<ast::Program>(r.value);
    const auto* statement =
        root && root->statements.size() == 1
            ? cursiv::ast_cast<ast::Assertion>(root->statements[0])
            : nullptr;
    const auto* atom =
        statement && statement->clause
            ? cursiv::ast_cast<ast::PredicateAtom>(statement->clause->head)
            : nullptr;
    const auto* variable = atom && atom->args.size() == 1
                               ? cursiv::ast_cast<ast::Variable>(atom->args[0])
                               : nullptr;
    CHECK(variable);
    if (variable) {
      CHECK(variable->name == name);
      CHECK(variable->parent == atom);
    }
  }
  // Racket's Datalog lexer terminates a percent comment at LF. A bare
  // carriage return remains inside the comment, including any apparent fact.
  for (const std::string source :
       {"% comment\rp(hidden).\np(visible).", "% comment\r\np(visible)."}) {
    const auto r =
        cursiv::test::expectCleanParse(*services.parser, source, source);
    const auto* root = cursiv::ast_cast<ast::Program>(r.value);
    CHECK(root);
    if (root) CHECK(root->statements.size() == 1);
    const auto* assertion =
        root && root->statements.size() == 1
            ? cursiv::ast_cast<ast::Assertion>(root->statements[0])
            : nullptr;
    const auto* atom =
        assertion && assertion->clause
            ? cursiv::ast_cast<ast::PredicateAtom>(assertion->clause->head)
            : nullptr;
    const auto* value = atom && atom->args.size() == 1
                            ? cursiv::ast_cast<ast::AtomConstant>(atom->args[0])
                            : nullptr;
    CHECK(value);
    if (value) CHECK(value->name == "visible");
  }
  cursiv::Document invalid(cursiv::TextDocument::create(
      "memory:datalog", "datalog", 0, "X :- add(1,2)."));
  invalid.language = &services;
  invalid.parseResult =
      services.parser->parse("X :- add(1,2).", cursiv::kNoCancel);
  const auto diagnostics =
      services.documentValidator->validateDocument(invalid, cursiv::kNoCancel);
  CHECK(invalid.parseResult.accepted);
  CHECK(!invalid.parseResult.cst().recovered());
  CHECK(invalid.parseResult.diagnostics.empty());
  REQUIRE(diagnostics.size() == 1);
  CHECK(diagnostics[0].code);
  if (diagnostics[0].code) CHECK(*diagnostics[0].code == "datalog.head");
  CHECK(diagnostics[0].range.begin == 0);
  CHECK(diagnostics[0].range.end == 13);
}
