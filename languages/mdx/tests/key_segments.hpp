#pragma once
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "mdx/ast.hpp"

template <class Language>
void check_key_segments(const Language& language) {
  namespace ast = mdx::ast;
  const std::string source = "SELECT {[D].&[a]]b]&[2]} ON 0 FROM [Cube]";
  const auto parsed = cursiv::test::expectCleanParse(*language.parser, source);

  const auto* select = parsed.template valueAs<ast::SelectStatement>();
  REQUIRE(select);
  REQUIRE(select->axes.size() == 1);
  const auto* set = cursiv::ast_cast<ast::SetExpr>(select->axes[0]->expr);
  REQUIRE(set);
  REQUIRE(set->items.size() == 1);
  const auto* key = cursiv::ast_cast<ast::KeyAccess>(set->items[0]);
  REQUIRE(key);
  REQUIRE(key->parts.size() == 2);
  CHECK(key->parts[0]->name == "a]b");
  CHECK(key->parts[1]->name == "2");
  REQUIRE(key->parts[0]->quoted);
  REQUIRE(key->parts[1]->quoted);
  CHECK(key->parent == set);
  CHECK(key->parts[0]->parent == key);
  const auto* object = cursiv::ast_cast<ast::Identifier>(key->object);
  REQUIRE(object);
  CHECK(object->name == "D");
  REQUIRE(object->quoted);
  CHECK(object->parent == key);
  const auto& span = parsed.cst()[key->parts[0]->cstNodeId];
  CHECK(std::string_view(source).substr(span.begin, span.end - span.begin) ==
        "&[a]]b]");
  const auto ordinary = cursiv::test::expectCleanParse(
      *language.parser, "SELECT {[D].[a]]b]} ON 0 FROM [Cube]");
  const auto* ordinarySelect =
      ordinary.template valueAs<ast::SelectStatement>();
  const auto* ordinarySet =
      ordinarySelect
          ? cursiv::ast_cast<ast::SetExpr>(ordinarySelect->axes[0]->expr)
          : nullptr;
  const auto* member =
      ordinarySet ? cursiv::ast_cast<ast::MemberAccess>(ordinarySet->items[0])
                  : nullptr;

  REQUIRE(member);
  CHECK(member->name == "a]b");
  REQUIRE(member->quoted);
  const auto rootKey = cursiv::test::expectCleanParse(
      *language.parser, "SELECT {&one&[two]} ON 0 FROM [Cube]");
  const auto* rootSelect = rootKey.template valueAs<ast::SelectStatement>();
  const auto* rootSet =
      rootSelect ? cursiv::ast_cast<ast::SetExpr>(rootSelect->axes[0]->expr)
                 : nullptr;
  const auto* identifier =
      rootSet ? cursiv::ast_cast<ast::KeyIdentifier>(rootSet->items[0])
              : nullptr;
  CHECK(identifier && identifier->parts.size() == 2 &&
        identifier->parts[0]->name == "one" && !identifier->parts[0]->quoted &&
        identifier->parts[1]->name == "two" && identifier->parts[1]->quoted);
}
