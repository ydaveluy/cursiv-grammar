#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "icon/CoreServices.hpp"
#include "icon/ast.hpp"

namespace icon_native_followup {
inline void run(const icon::IconCoreServices& services) {
  const std::string source = R"icon(
# Native 9.5.25a syntax, with explicit semicolons where useful.
invocable _worker, "+":2
record Empty()
procedure blank()
end
procedure _worker(rest[])
  local foo_bar;
  initial foo_bar := 0;
  foo_bar := [];
  foo_bar +:= 2;
  choice := 1 | 2 | 3;
  big := 123456789012345678901234567890;
  write(16rFF, 2e-3, 1., 'abc', "a\"b");
  write(, 1,,);
  values := [1,,3];
  alias := $<1,2$>;
  emptyBlock := $($);
  result := if 1 then 2;
  while 0;
  until 1;
  every 1 to 2;
  suspend;
  return;
end
)icon";
  const auto result = cursiv::test::expectCleanParse(*services.parser, source);
  const auto* program = result.valueAs<icon::ast::Program>();
  CHECK(program && program->declarations.size() == 4);
  bool invocable = false, record = false, blank = false, radix = false,
       large = false;
  bool real = false, cset = false, escaped = false, augmented = false,
       alternative = false;
  bool nullArguments = false, nullList = false, emptyList = false,
       emptyBlock = false;
  bool ifNoElse = false, whileNoDo = false, untilNoDo = false,
       everyNoDo = false;
  bool bareSuspend = false, bareReturn = false;
  for (const auto* node : result.nodes()) {
    if (const auto* declaration =
            cursiv::ast_cast<icon::ast::InvocableDeclaration>(node))
      invocable |= declaration->items.size() == 2 &&
                   declaration->items[0]->name == "_worker" &&
                   declaration->items[1]->name == "\"+\"" &&
                   declaration->items[1]->arity == "2";
    if (const auto* declaration =
            cursiv::ast_cast<icon::ast::RecordDeclaration>(node))
      record |= declaration->name == "Empty" && declaration->fields.empty();
    if (const auto* declaration = cursiv::ast_cast<icon::ast::Procedure>(node))
      blank |= declaration->name == "blank" && declaration->body.empty();
    if (const auto* literal = cursiv::ast_cast<icon::ast::IntLit>(node)) {
      radix |= literal->text == "16rFF";
      large |= literal->text == "123456789012345678901234567890";
    }
    if (const auto* literal = cursiv::ast_cast<icon::ast::RealLit>(node))
      real |= literal->text == "2e-3";
    if (const auto* literal = cursiv::ast_cast<icon::ast::CsetLit>(node))
      cset |= literal->text == "'abc'";
    if (const auto* literal = cursiv::ast_cast<icon::ast::StringLit>(node))
      escaped |= literal->text == "\"a\\\"b\"";
    if (const auto* binary = cursiv::ast_cast<icon::ast::BinaryExpr>(node)) {
      augmented |= binary->op == "+:=";
      const auto* right =
          cursiv::ast_cast<icon::ast::BinaryExpr>(binary->right);
      alternative |= binary->op == "|" && right && right->op == "|";
    }
    if (const auto* call = cursiv::ast_cast<icon::ast::CallExpr>(node))
      nullArguments |= call->args.size() == 4 &&
                       cursiv::ast_cast<icon::ast::NullExpr>(call->args[0]) &&
                       cursiv::ast_cast<icon::ast::NullExpr>(call->args[2]) &&
                       cursiv::ast_cast<icon::ast::NullExpr>(call->args[3]);
    if (const auto* list = cursiv::ast_cast<icon::ast::ListLit>(node)) {
      emptyList |= list->items.empty();
      nullList |= list->items.size() == 3 &&
                  cursiv::ast_cast<icon::ast::NullExpr>(list->items[1]);
    }
    if (const auto* block = cursiv::ast_cast<icon::ast::Block>(node))
      emptyBlock |= block->body.empty();
    if (const auto* control = cursiv::ast_cast<icon::ast::IfExpr>(node))
      ifNoElse |= !control->elseValue;
    if (const auto* control = cursiv::ast_cast<icon::ast::WhileExpr>(node))
      whileNoDo |= !control->doClause;
    if (const auto* control = cursiv::ast_cast<icon::ast::UntilExpr>(node))
      untilNoDo |= !control->doClause;
    if (const auto* control = cursiv::ast_cast<icon::ast::EveryExpr>(node))
      everyNoDo |= !control->doClause;
    if (const auto* control = cursiv::ast_cast<icon::ast::SuspendExpr>(node))
      bareSuspend |= !control->value;
    if (const auto* control = cursiv::ast_cast<icon::ast::ReturnExpr>(node))
      bareReturn |= !control->value;
  }
  CHECK(invocable && record && blank && radix && large && real && cset &&
        escaped && augmented && alternative && nullArguments && nullList &&
        emptyList && emptyBlock && ifNoElse && whileNoDo && untilNoDo &&
        everyNoDo && bareSuspend && bareReturn);
  {
    const auto lines = cursiv::test::expectCleanParse(
        *services.parser,
        "procedure "
        "lines()\nwrite(1)\nwrite(2)\n+3\nreturn\nwrite(4)\n(5)\nend\n");
    const auto* root = lines.valueAs<icon::ast::Program>();
    const auto* procedure =
        root && root->declarations.size() == 1
            ? cursiv::ast_cast<icon::ast::Procedure>(root->declarations[0])
            : nullptr;
    CHECK(procedure && procedure->body.size() == 6);
    if (procedure && procedure->body.size() == 6) {
      const auto* returned =
          cursiv::ast_cast<icon::ast::ReturnExpr>(procedure->body[3]);
      CHECK(cursiv::ast_cast<icon::ast::PrefixExpr>(procedure->body[2]) &&
            returned && !returned->value &&
            cursiv::ast_cast<icon::ast::ExprList>(procedure->body[5]));
    }
  }
  {
    // A line end separates what the same line would join.
    const auto ends = cursiv::test::expectCleanParse(*services.parser, R"icon(
procedure ends()
  a := b +
    c
  + d % e
  % f
  g(1)
  (2)
  h.i[3]{4}; [5]
  return j
  return
  k
  { suspend l do break
    m }
end
)icon");
    const auto* root = ends.valueAs<icon::ast::Program>();
    const auto* procedure =
        root && root->declarations.size() == 1
            ? cursiv::ast_cast<icon::ast::Procedure>(root->declarations[0])
            : nullptr;
    const std::vector<std::string_view> texts{
        "a := b +\n    c", "+ d % e\n  % f",
        "g(1)",            "(2)",
        "h.i[3]{4}",       "[5]",
        "return j",        "return",
        "k",               "{ suspend l do break\n    m }"};
    CHECK(procedure && procedure->body.size() == texts.size());
    if (procedure && procedure->body.size() == texts.size()) {
      const auto& body = procedure->body;
      for (std::size_t i = 0; i < texts.size(); ++i)
        CHECK(ends.cst().text(body[i]->cstNodeId) == texts[i]);
      const auto* assigned = cursiv::ast_cast<icon::ast::BinaryExpr>(body[0]);
      const auto* sum =
          assigned ? cursiv::ast_cast<icon::ast::BinaryExpr>(assigned->right)
                   : nullptr;
      CHECK(sum && assigned->op == ":=" && sum->op == "+");
      const auto* outer = cursiv::ast_cast<icon::ast::BinaryExpr>(body[1]);
      const auto* inner =
          outer ? cursiv::ast_cast<icon::ast::BinaryExpr>(outer->left)
                : nullptr;
      CHECK(inner && outer->op == "%" && inner->op == "%" &&
            cursiv::ast_cast<icon::ast::PrefixExpr>(inner->left));
      const auto* block = cursiv::ast_cast<icon::ast::Block>(body[9]);
      CHECK(block && block->body.size() == 2);
      const auto* suspended =
          block ? cursiv::ast_cast<icon::ast::SuspendExpr>(block->body[0])
                : nullptr;
      const auto* broken =
          suspended && suspended->doClause
              ? cursiv::ast_cast<icon::ast::BreakExpr>(suspended->doClause)
              : nullptr;
      CHECK(suspended && suspended->value && broken && !broken->value);
    }
  }
  for (const char* source :
       {"procedure f()\nwrite(2r2)\nend\n", "procedure f()\nwrite(37r1)\nend\n",
        "procedure f()\nwrite(1.0e1e2)\nend\n"}) {
    const auto bad = services.parser->parse(source, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
  for (const char* source : {"procedure f(a[],b)\nend\n", "invocable foo:2\n",
                             "procedure f()\nsuspend do write(1)\nend\n"}) {
    const auto validated =
        cursiv::test::validationHelper(services, std::string(source));
    CHECK(validated.diagnostics.size() == 1);
  }
  cursiv::test::expectCleanParse(*services.parser,
                                 "# empty native compilation unit\n");
}
}  // namespace icon_native_followup
