#pragma once
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "jpa/ast.hpp"
namespace jpa_native_followup {
template <class Language>
void run(const Language& language) {
  namespace a = jpa::ast;

  struct Numeric {
    const char* source;
    double value;
  };
  for (const auto& c :
       {Numeric{"SELECT e FROM Employee e WHERE e.x = .5", .5},
        Numeric{"SELECT e FROM Employee e WHERE e.x = 12L", 12},
        Numeric{"SELECT e FROM Employee e WHERE e.x = 1.e2D", 100},
        Numeric{"SELECT e FROM Employee e WHERE e.x = .25F", .25}}) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, c.source, c.source);
    const auto* document = result.template valueAs<a::Document>();
    const auto* select =
        document ? cursiv::ast_cast<a::SelectStatement>(document->statement)
                 : nullptr;
    const auto* relation =
        select ? cursiv::ast_cast<a::BinaryExpr>(select->where) : nullptr;
    const auto* number =
        relation ? cursiv::ast_cast<a::NumberLit>(relation->right) : nullptr;
    CHECK(number && number->parent == relation && number->value == c.value);
  }
  const auto parseCase = [&](std::string_view source, auto inspect) {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* document = result.template valueAs<a::Document>();
    const auto* select =
        document ? cursiv::ast_cast<a::SelectStatement>(document->statement)
                 : nullptr;
    CHECK(select);
    if (select) inspect(*select);
  };
  for (const std::string_view alias :
       {"é", "Ⅻ", "￥", "‿", "a\u0301", "a\u0903", "a\u0661", "a\u200c",
        "a\x01", "SELECTé", "FROM\u0301"}) {
    const std::string source =
        "SELECT " + std::string(alias) + " FROM Société " + std::string(alias) +
        " WHERE " + std::string(alias) + ".naïve = :" + std::string(alias);
    parseCase(source, [&](const auto& select) {
      const auto* range = select.from.size() == 1
                              ? cursiv::ast_cast<a::IdVarDecl>(select.from[0])
                              : nullptr;
      const auto* relation = cursiv::ast_cast<a::BinaryExpr>(select.where);
      const auto* path =
          relation ? cursiv::ast_cast<a::PathExpr>(relation->left) : nullptr;
      const auto* parameter =
          relation ? cursiv::ast_cast<a::InputParam>(relation->right) : nullptr;
      CHECK(range && range->range && range->range->schemaName == "Société" &&
            range->range->alias == alias && range->range->parent == range &&
            path && path->segments.size() == 2 && path->segments[0] == alias &&
            path->segments[1] == "naïve" && path->parent == relation &&
            parameter && parameter->text == alias && !parameter->positional &&
            parameter->parent == relation);
    });
  }
  for (const std::string_view alias : {"\u0301a", "\u0661a", "😀", "a+"}) {
    const std::string source = "SELECT e FROM Employee " + std::string(alias);
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  parseCase("SELECT e FROM Employee e WHERE e.name LIKE 'a' ESCAPE :escape",
            [&](const auto& select) {
              const auto* like = cursiv::ast_cast<a::LikeExpr>(select.where);
              const auto* parameter =
                  like ? cursiv::ast_cast<a::InputParam>(like->escape)
                       : nullptr;
              CHECK(parameter && !parameter->positional &&
                    parameter->text == "escape" && parameter->parent == like);
            });
  parseCase("SELECT e FROM Employee e WHERE e.name LIKE 'a' ESCAPE ''''",
            [&](const auto& select) {
              const auto* like = cursiv::ast_cast<a::LikeExpr>(select.where);
              const auto* character =
                  like ? cursiv::ast_cast<a::CharLit>(like->escape) : nullptr;
              CHECK(character && character->value == "'");
            });
  parseCase(
      R"jpql(SELECT e FROM Employee e WHERE TRIM('\' FROM e.name) = e.name)jpql",
      [&](const auto& select) {
        const auto* relation = cursiv::ast_cast<a::BinaryExpr>(select.where);
        const auto* trim =
            relation ? cursiv::ast_cast<a::TrimExpr>(relation->left) : nullptr;
        const auto* character =
            trim ? cursiv::ast_cast<a::CharLit>(trim->trimChar) : nullptr;
        CHECK(character && character->value == "\\");
      });
  parseCase(
      "SELECT $e FROM Employee $e WHERE TRIM(BOTH :trim FROM $e.name) = "
      "$e.name",
      [&](const auto& select) {
        const auto* relation = cursiv::ast_cast<a::BinaryExpr>(select.where);
        const auto* trim =
            relation ? cursiv::ast_cast<a::TrimExpr>(relation->left) : nullptr;
        const auto* parameter =
            trim ? cursiv::ast_cast<a::InputParam>(trim->trimChar) : nullptr;
        const auto* range = select.from.size() == 1
                                ? cursiv::ast_cast<a::IdVarDecl>(select.from[0])
                                : nullptr;
        CHECK(parameter && parameter->text == "trim" &&
              trim->spec == a::TrimSpec::both && parameter->parent == trim &&
              range && range->range && range->range->alias == "$e");
      });
  for (const auto source :
       {"SELECT e FROM Employee e WHERE e.x = ?0",
        "SELECT e FROM Employee e WHERE e.x = ?000",
        "SELECT e FROM Employee e WHERE e.x = ?1 AND e.y = :y"}) {
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.document->parseResult.accepted &&
          !validation.document->parseResult.cst().recovered() &&
          validation.diagnostics.size() == 1 &&
          validation.diagnostics[0].code ==
              (std::string_view(source).find(":y") != std::string_view::npos
                   ? "jpa.parameter-style"
                   : "jpa.parameter-index"));
  }
  const auto valid = cursiv::test::validationHelper(
      language.language,
      "SELECT e FROM Employee e WHERE e.x = ?01 OR e.x = ?1");
  CHECK(valid.document->parseResult.accepted &&
        !valid.document->parseResult.cst().recovered() &&
        valid.diagnostics.empty());
  const auto reserved = cursiv::test::validationHelper(
      language.language, "SELECT unknown FROM Employee unknown");
  CHECK(reserved.document->parseResult.accepted &&
        !reserved.document->parseResult.cst().recovered() &&
        reserved.diagnostics.size() == 1 &&
        reserved.diagnostics[0].code == "jpa.alias-reserved");
  const auto bad = language.language.parser->parse(
      "SELECT e FROM Employee e WHERE e.x = 1.2L", cursiv::kNoCancel);
  CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
}
}  // namespace jpa_native_followup
