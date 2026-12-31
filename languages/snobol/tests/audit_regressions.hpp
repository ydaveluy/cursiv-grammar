#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "snobol/ast.hpp"
#include "snobol/generated/Snobol/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = snobol::generated::Snobol::createParser();

  namespace ast = snobol::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser, " X = replace('abc','a','b','extra')\nEND\n");

  auto* d = as<ast::Program>(r.value);
  auto* st = d && !d->lines.empty() ? as<ast::Statement>(d->lines[0]) : nullptr;
  auto* c = st && !st->replacement.empty()
                ? as<ast::FunctionCall>(st->replacement[0])
                : nullptr;
  CHECK(c && c->fn == ast::Builtin::replace && c->args.size() == 4);
  for (const char* source : {" X = 2^3^4\nEND\n", " X = 2**3**4\nEND\n",
                             " X = 2!3!4\nEND\n", " X = 8/2*2\nEND\n"}) {
    const auto power_result =
        cursiv::test::expectCleanParse(*parser, source, source);
    const auto* root = power_result.valueAs<ast::Program>();
    const auto* statement =
        root && !root->lines.empty()
            ? cursiv::ast_cast<ast::Statement>(root->lines[0])
            : nullptr;
    const auto* outer =
        statement && statement->replacement.size() == 1
            ? cursiv::ast_cast<ast::BinaryExpr>(statement->replacement[0])
            : nullptr;
    const auto* right =
        outer ? cursiv::ast_cast<ast::BinaryExpr>(outer->right) : nullptr;
    CHECK(outer && right);
    if (outer && right) {
      CHECK((outer->op == ast::Operator::pow &&
             right->op == ast::Operator::pow) ||
            (outer->op == ast::Operator::divide &&
             right->op == ast::Operator::multiply));
    }
  }
  // Subscripts are glued to their element, between `[]` or `<>`.
  for (const char* source :
       {" A[1,I + 1] = B[I ',' J]\nEND\n", " A<1,I + 1> = B<I ',' J>\nEND\n"}) {
    const auto parsed = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* root = parsed.valueAs<ast::Program>();
    const auto* statement =
        root && !root->lines.empty()
            ? cursiv::ast_cast<ast::Statement>(root->lines[0])
            : nullptr;
    REQUIRE(statement && statement->subject &&
            statement->subject->subscript.size() == 2 &&
            statement->replacement.size() == 1);
    const auto& subscript = statement->subject->subscript;
    REQUIRE(subscript[0]->value.size() == 1 && subscript[1]->value.size() == 1);
    const auto* first =
        cursiv::ast_cast<ast::IntegerLiteral>(subscript[0]->value[0]);
    CHECK(first && first->value == 1);
    CHECK(cursiv::ast_cast<ast::BinaryExpr>(subscript[1]->value[0]));
    const auto* element =
        cursiv::ast_cast<ast::Subject>(statement->replacement[0]);
    CHECK(element && element->name == "B" && element->subscript.size() == 1 &&
          element->subscript[0]->value.size() == 3);
  }
  {
    const std::string source =
        " X = A[1][2] SORT(A)[1,] (B)[2]\n X = A [1]\nEND\n";
    const auto parsed = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* root = parsed.valueAs<ast::Program>();
    REQUIRE(root && root->lines.size() == 3);
    const auto* chained = cursiv::ast_cast<ast::Statement>(root->lines[0]);
    const auto* apart = cursiv::ast_cast<ast::Statement>(root->lines[1]);
    REQUIRE(chained && chained->replacement.size() == 3 && apart &&
            apart->replacement.size() == 2);
    const auto* item = cursiv::ast_cast<ast::Subject>(chained->replacement[0]);
    REQUIRE(item && item->element && item->subscript.size() == 1);
    const auto* array = cursiv::ast_cast<ast::Subject>(item->element);
    CHECK(array && array->name == "A" && array->subscript.size() == 1);
    const auto* call = cursiv::ast_cast<ast::Subject>(chained->replacement[1]);
    CHECK(call && cursiv::ast_cast<ast::FunctionCall>(call->element) &&
          call->subscript.size() == 2 && call->subscript[1]->value.empty());
    const auto* name = cursiv::ast_cast<ast::Subject>(apart->replacement[0]);
    CHECK(name && name->subscript.empty());
  }
  CHECK(!parser->parse(" X = A <1>\nEND\n", cursiv::kNoCancel)
             .diagnostics.empty());
  const auto branches = cursiv::test::expectCleanParse(
      *parser,
      " X_1.A = REPLACE('abc','a','b') :S(YES)F(NO)\n"
      " &TRIM =\n :f(NO)s(YES)\nend\n");

  const auto* root = branches.valueAs<ast::Program>();
  CHECK(root && root->lines.size() == 4);
  if (root && root->lines.size() == 4) {
    const auto* first = cursiv::ast_cast<ast::Statement>(root->lines[0]);
    const auto* second = cursiv::ast_cast<ast::Statement>(root->lines[1]);
    const auto* jump = cursiv::ast_cast<ast::GotoLine>(root->lines[2]);
    const auto* call =
        first && first->replacement.size() == 1
            ? cursiv::ast_cast<ast::FunctionCall>(first->replacement[0])
            : nullptr;
    CHECK(first && first->subject && first->subject->name == "X_1.A" &&
          first->hasReplacement && call && call->fn == ast::Builtin::replace);
    const auto* transfer = first ? first->transfer : nullptr;
    CHECK(transfer && transfer->mode == "S" &&
          transfer->label.refText == "YES" && transfer->next &&
          transfer->next->mode == "F" && transfer->next->label.refText == "NO");
    CHECK(second && second->subject && second->subject->keyword &&
          second->hasReplacement && second->replacement.empty());
    CHECK(jump && jump->transfer && jump->transfer->mode == "f" &&
          jump->transfer->next && jump->transfer->next->mode == "s");
  }
}
}  // namespace audit_regressions
