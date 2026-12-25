#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "xquery/ast.hpp"
#include "xquery/generated/XQuery/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = xquery::generated::XQuery::createParser();

  namespace ast = xquery::ast;
  cursiv::test::expectCleanParse(*parser, "declare variable $é := 1; $é");

  auto numbers =
      cursiv::test::expectCleanParse(*parser, "(1.0000000000000000001, 1.0e0)");

  auto destruct =
      cursiv::test::expectCleanParse(*parser,
                                     "let $( $a, $b ) := (1,2), $[ $c, $d ] := "
                                     "[1,2], ${ $e, $f } := map{} return $a");

  auto body = [](cursiv::AstNode* root) -> ast::Expr* {
    auto* q = as<ast::QueryList>(root);
    auto* seq = q && !q->modules.empty() && q->modules[0]->main
                    ? as<ast::SequenceExpr>(q->modules[0]->main->body)
                    : nullptr;
    return seq && !seq->items.empty() ? seq->items[0] : nullptr;
  };
  auto* paren = as<ast::ParenExpr>(body(numbers.value));
  auto* seq = paren ? paren->body : nullptr;
  auto* decimal = seq && seq->items.size() == 2
                      ? as<ast::DecimalLiteral>(seq->items[0])
                      : nullptr;
  auto* floating = seq && seq->items.size() == 2
                       ? as<ast::DecimalLiteral>(seq->items[1])
                       : nullptr;
  CHECK(decimal && floating && decimal->value == "1.0000000000000000001" &&
        !decimal->isDouble && floating->isDouble && floating->value == "1.0e0");
  auto* flwor = as<ast::FlworExpr>(body(destruct.value));
  auto* let = flwor && !flwor->clauses.empty()
                  ? std::get_if<ast::LetClause*>(&flwor->clauses[0])
                  : nullptr;
  CHECK(let && *let && (*let)->bindings.size() == 3 &&
        (*let)->bindings[0]->destructuring == "(" &&
        (*let)->bindings[1]->destructuring == "[" &&
        (*let)->bindings[2]->destructuring == "{");
  for (const char* source : {"0x7fff_ffff_ffff_ffff", "0b111_111", "6__3"}) {
    const auto number_result =
        cursiv::test::expectCleanParse(*parser, source, source);
    const auto* number =
        cursiv::ast_cast<ast::IntLiteral>(body(number_result.value));
    CHECK(number && number->value == (source[1] == 'x' ? INT64_MAX : 63));
  }
  for (const char* source : {"1_000.2_5", "1_0e+2__0"}) {
    const auto number_result =
        cursiv::test::expectCleanParse(*parser, source, source);
    const auto* number =
        cursiv::ast_cast<ast::DecimalLiteral>(body(number_result.value));
    CHECK(number && number->value == source);
  }
  for (const char* source : {"0x_1", "0x1_", "0b_1", "0b1_", "1_", "1e2_"}) {
    const auto invalid = parser->parse(source, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
  for (const std::string& source :
       {std::string("0x8000000000000000"),
        std::string("0b1") + std::string(63, '0')}) {
    const auto overflow = parser->parse(source, cursiv::kNoCancel);
    CHECK(!overflow.diagnostics.empty());
  }
}
}  // namespace audit_regressions
