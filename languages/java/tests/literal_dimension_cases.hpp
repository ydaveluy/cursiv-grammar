#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "java/ast.hpp"

inline void java_literal_dimension_cases(const cursiv::Parser& parser) {
  namespace ast = java::ast;
  for (unsigned slashes = 0; slashes < 6; ++slashes) {
    const std::string literal = "\"\"\"\ntext " + std::string(slashes, '\\') +
                                "\"\"\"" + (slashes % 2 ? " rest\n\"\"\"" : "");
    const std::string source =
        "class T {String s=" + literal + "; int after=1;}";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    unsigned blocks = 0, declarations = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* block = cursiv::ast_cast<ast::TextBlockLit>(node)) {
        ++blocks;
        CHECK(block->text == literal);
      }
      declarations += cursiv::ast_cast<ast::VarDeclarator>(node) != nullptr;
    }
    CHECK(blocks == 1);
    CHECK(declarations == 2);
  }
  const std::string literal = "\"\"\" \f\t\r\nbody\\\r\nmore\r\n\"\"\"";
  const std::string source = "class T {String s=" + literal + ";}";
  const auto text = cursiv::test::expectCleanParse(parser, source, source);
  for (const auto* node : text.nodes())
    if (const auto* block = cursiv::ast_cast<ast::TextBlockLit>(node))
      CHECK(block->text == literal);

  const auto result = cursiv::test::expectCleanParse(
      parser,
      "@java.lang.annotation.Target(java.lang.annotation.ElementType.TYPE_USE) "
      "@interface A {} class T {"
      "int a @A [], b @A [/*[*/] @A [];"
      "int f() @A [] {return null;}"
      "void m(int p @A [], String @A ... args){}"
      "Object n=new int @A [1] @A [];"
      "void loop(int[][] values){for(int item @A []:values){}}"
      "} record R(String @A ... args){}");
  unsigned declarations = 0, methods = 0, parameters = 0, arrays = 0;
  unsigned iterations = 0, components = 0;
  for (const auto* node : result.nodes()) {
    if (const auto* decl = cursiv::ast_cast<ast::VarDeclarator>(node)) {
      if (decl->name == "a" || decl->name == "b") {
        ++declarations;
        REQUIRE(decl->extraDims.size() == (decl->name == "a" ? 1u : 2u));
        for (const auto* dim : decl->extraDims) {
          REQUIRE(dim);
          REQUIRE(!dim->size);
          REQUIRE(dim->annotations.size() == 1);
          CHECK(dim->parent == decl);
        }
      }
    }
    if (const auto* method = cursiv::ast_cast<ast::MethodDecl>(node)) {
      if (method->name == "f") {
        ++methods;
        REQUIRE(method->returnExtraDims.size() == 1);
        REQUIRE(method->returnExtraDims[0]->annotations.size() == 1);
      }
    }
    if (const auto* param = cursiv::ast_cast<ast::Param>(node)) {
      if (param->name == "p") {
        ++parameters;
        REQUIRE(param->extraDims.size() == 1);
        REQUIRE(param->extraDims[0]->annotations.size() == 1);
      }
      if (param->name == "args") {
        ++parameters;
        REQUIRE(param->varargs);
        REQUIRE(param->varargsAnnotations.size() == 1);
      }
    }
    if (const auto* array = cursiv::ast_cast<ast::NewArrayExpr>(node)) {
      ++arrays;
      REQUIRE(array->dimensions.size() == 2);
      REQUIRE(array->dimensions[0]->size);
      REQUIRE(!array->dimensions[1]->size);
      REQUIRE(array->dimensions[0]->annotations.size() == 1);
      REQUIRE(array->dimensions[1]->annotations.size() == 1);
    }
    if (const auto* loop = cursiv::ast_cast<ast::ForEachStmt>(node)) {
      ++iterations;
      REQUIRE(loop->extraDims.size() == 1);
      REQUIRE(loop->extraDims[0]->annotations.size() == 1);
    }
    if (const auto* component = cursiv::ast_cast<ast::RecordComponent>(node)) {
      ++components;
      REQUIRE(component->varargs);
      REQUIRE(component->varargsAnnotations.size() == 1);
    }
  }
  CHECK(declarations == 2);
  CHECK(methods == 1);
  CHECK(parameters == 2);
  CHECK(arrays == 1);
  CHECK(iterations == 1);
  CHECK(components == 1);
}
