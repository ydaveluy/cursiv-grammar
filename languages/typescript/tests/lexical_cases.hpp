#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "typescript/ast.hpp"

inline void typescript_lexical_cases(const cursiv::Parser& parser) {
  namespace ast = typescript::ast;

  auto program = [](const cursiv::ParseResult& result) {
    return result.accepted && !result.cst().recovered() &&
                   result.diagnostics.empty()
               ? cursiv::ast_cast<ast::Program>(result.value)
               : nullptr;
  };
  for (const std::string space : {"\u00a0", "\u1680", "\u2000", "\u202f",
                                  "\u3000", "\ufeff", "\u2028", "\u2029"}) {
    const std::string source = "const" + space + "value=1;";
    const auto result = parser.parse(source, cursiv::kNoCancel);
    const auto* root = program(result);
    const auto* decl = root && root->body.size() == 1
                           ? cursiv::ast_cast<ast::VarDecl>(root->body[0])
                           : nullptr;
    REQUIRE(decl);
    CHECK(decl->declarations.size() == 1);
  }
  for (const std::string prefix : {"\ufeff", "#!node", "\ufeff#!node"}) {
    const std::string source = prefix + "\nconst value=1;";
    const auto result = parser.parse(source, cursiv::kNoCancel);
    const auto* root = program(result);
    REQUIRE(root);
    CHECK(root->prologue == prefix);
    CHECK(root->body.size() == 1);
  }
  REQUIRE(
      !program(parser.parse("\n#!node\nconst value=1;", cursiv::kNoCancel)));
  for (const std::string line : {"\r", "\n", "\r\n", "\u2028", "\u2029"}) {
    const std::string source = "let a=1;// comment" + line + "let b=2;";
    const auto result = parser.parse(source, cursiv::kNoCancel);
    const auto* root = program(result);
    REQUIRE(root);
    REQUIRE(root->body.size() == 2);
    const std::string prologueSource =
        "#!/usr/bin/env node" + line + "const value=1;";
    const auto prologue = parser.parse(prologueSource, cursiv::kNoCancel);
    const auto* prologueRoot = program(prologue);
    REQUIRE(prologueRoot);
    REQUIRE(prologueRoot->body.size() == 1);
    const std::string returnSource =
        "function f(){return// comment" + line + "1;}";
    const auto returned = parser.parse(returnSource, cursiv::kNoCancel);
    const auto* functionRoot = program(returned);
    const auto* function =
        functionRoot && functionRoot->body.size() == 1
            ? cursiv::ast_cast<ast::FunctionDecl>(functionRoot->body[0])
            : nullptr;
    const auto* returnedNode =
        function && function->body && function->body->body.size() == 2
            ? cursiv::ast_cast<ast::ReturnStmt>(function->body->body[0])
            : nullptr;
    REQUIRE(returnedNode);
    CHECK(!returnedNode->argument);
  }
  const auto continued =
      parser.parse("const value=\"a\\\r\nb\";", cursiv::kNoCancel);
  REQUIRE(program(continued));
  const auto objects = parser.parse(
      "const o={ [Symbol.iterator](){return this;},"
      "*[\"items\"](){yield 1;}, value:2};",
      cursiv::kNoCancel);
  const auto* root = program(objects);
  const auto* decl = root && root->body.size() == 1
                         ? cursiv::ast_cast<ast::VarDecl>(root->body[0])
                         : nullptr;
  const auto* object =
      decl && decl->declarations.size() == 1
          ? cursiv::ast_cast<ast::ObjectLit>(decl->declarations[0]->init)
          : nullptr;
  REQUIRE(object);
  REQUIRE(object->properties.size() == 3);
  REQUIRE(object->properties[0]->isMethod);
  CHECK(object->properties[1]->isGenerator);
}
