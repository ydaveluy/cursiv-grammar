#pragma once

#include <initializer_list>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "elixir/ast.hpp"

namespace elixir::tests {

// Semantic regressions: inspect nodes, values and grouping after a clean parse.
inline void audit_regressions(const cursiv::Parser& parser) {
  const auto check = [&]<class T>(std::string_view source,
                                  std::string_view first, std::size_t holes,
                                  bool emptyHole = false) {
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* block = result.valueAs<elixir::ast::Block>();

    REQUIRE(block);
    REQUIRE(block->body.size() == 1);
    const auto* literal = cursiv::ast_cast<T>(block->body[0]);
    REQUIRE(literal);
    REQUIRE(literal->holes.size() == holes);
    REQUIRE(literal->texts.size() == holes + 1);
    CHECK(literal->texts[0] == first);
    if (first.empty())
      for (const auto text : literal->texts) CHECK(text.empty());
    if (emptyHole) {
      const auto* body =
          cursiv::ast_cast<elixir::ast::Block>(literal->holes[0]);
      REQUIRE(body);
      CHECK(body->body.empty());
    }
  };
  check.operator()<elixir::ast::StringLit>(R"("#{1}#{2}")", "", 2);
  check.operator()<elixir::ast::StringLit>(R"("#{}")", "", 1, true);
  check.operator()<elixir::ast::StringLit>(R"("# x \#{y} #{1}")",
                                           R"(# x \#{y} )", 1);
  check.operator()<elixir::ast::CharlistLit>(R"('#{1}#{2}')", "", 2);
  check.operator()<elixir::ast::CharlistLit>(R"('#{}')", "", 1, true);
  check.operator()<elixir::ast::CharlistLit>(R"('# x \#{y} #{1}')",
                                             R"(# x \#{y} )", 1);
  const auto heredocs = [&]<class T>(std::string_view source,
                                     std::string_view expected) {
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* block = result.valueAs<elixir::ast::Block>();

    REQUIRE(block);
    REQUIRE(block->body.size() == 2);
    const auto* first = cursiv::ast_cast<T>(block->body[0]);
    const auto* second = cursiv::ast_cast<T>(block->body[1]);
    REQUIRE(first);
    REQUIRE(second);
    REQUIRE(first->texts.size() == 2);
    REQUIRE(first->holes.size() == 1);
    CHECK(first->texts[0] == expected);
    CHECK(first->texts[1] == "\n");
    REQUIRE(second->texts.size() == 1);
    CHECK(second->holes.empty());
    CHECK(second->texts[0] == "\nnext\n");
  };
  heredocs.operator()<elixir::ast::MultiStringLit>(R"("""
a " b "" c #{1}
"""
"""
next
""")",
                                                   "\na \" b \"\" c ");
  heredocs.operator()<elixir::ast::MultiCharlistLit>(R"('''
a ' b '' c #{1}
'''
'''
next
''')",
                                                     "\na ' b '' c ");
  for (const auto source : {std::string_view{"x"}, std::string_view{"case"}}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* block = result.valueAs<elixir::ast::Block>();

    REQUIRE(block);
    REQUIRE(block->body.size() == 1);
    const auto* var = cursiv::ast_cast<elixir::ast::VarRef>(block->body[0]);
    REQUIRE(var);
    CHECK(var->name == source);
  }
  const auto expression =
      [](const cursiv::ParseResult& result) -> const elixir::ast::Expr* {
    const auto* block = result.valueAs<elixir::ast::Block>();
    if (!block || block->body.size() != 1) return nullptr;
    return block->body[0];
  };
  const auto isvar = [](const elixir::ast::Expr* node, std::string_view name) {
    const auto* var = cursiv::ast_cast<elixir::ast::VarRef>(node);
    return var && var->name == name;
  };
  const auto isint = [](const elixir::ast::Expr* node, std::string_view text) {
    const auto* integer = cursiv::ast_cast<elixir::ast::IntegerLit>(node);
    return integer && integer->text == text;
  };
  for (const auto source :
       {std::string_view{"x = &foo/1"}, std::string_view{"x = &+/2"}}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* match =
        cursiv::ast_cast<elixir::ast::BinaryExpr>(expression(result));
    const auto* amp =
        match ? cursiv::ast_cast<elixir::ast::AmpExpr>(match->right) : nullptr;
    const auto* divide =
        amp ? cursiv::ast_cast<elixir::ast::BinaryExpr>(amp->operand) : nullptr;
    REQUIRE(match);
    CHECK(match->op == elixir::ast::Operator::pattern_match);
    REQUIRE(isvar(match->left, "x"));
    REQUIRE(divide);
    CHECK(divide->op == elixir::ast::Operator::divide);
    if (source == "x = &foo/1") {
      REQUIRE(isvar(divide->left, "foo"));
      REQUIRE(isint(divide->right, "1"));
    } else {
      const auto* op = cursiv::ast_cast<elixir::ast::OperatorLit>(divide->left);
      REQUIRE(op);
      CHECK(op->text == "+");
      REQUIRE(isint(divide->right, "2"));
    }
  }
  {
    const auto result = cursiv::test::expectCleanParse(parser, "x = y = z");
    const auto* outer =
        cursiv::ast_cast<elixir::ast::BinaryExpr>(expression(result));
    const auto* inner =
        outer ? cursiv::ast_cast<elixir::ast::BinaryExpr>(outer->right)
              : nullptr;
    REQUIRE(outer);
    REQUIRE(inner);
    CHECK(outer->op == elixir::ast::Operator::pattern_match);
    CHECK(inner->op == elixir::ast::Operator::pattern_match);
    REQUIRE(isvar(outer->left, "x"));
    REQUIRE(isvar(inner->left, "y"));
    CHECK(isvar(inner->right, "z"));
  }
  {
    const auto result = cursiv::test::expectCleanParse(parser, "&x = y");
    const auto* amp =
        cursiv::ast_cast<elixir::ast::AmpExpr>(expression(result));
    const auto* match =
        amp ? cursiv::ast_cast<elixir::ast::BinaryExpr>(amp->operand) : nullptr;
    REQUIRE(match);
    CHECK(match->op == elixir::ast::Operator::pattern_match);
    REQUIRE(isvar(match->left, "x"));
    CHECK(isvar(match->right, "y"));
  }
  {
    const auto result = cursiv::test::expectCleanParse(parser, "&(&1 + &2)");
    const auto* amp =
        cursiv::ast_cast<elixir::ast::AmpExpr>(expression(result));
    const auto* nested =
        amp ? cursiv::ast_cast<elixir::ast::NestedExpr>(amp->operand) : nullptr;
    const auto* add =
        nested ? cursiv::ast_cast<elixir::ast::BinaryExpr>(nested->inner)
               : nullptr;
    const auto* left =
        add ? cursiv::ast_cast<elixir::ast::AmpExpr>(add->left) : nullptr;
    const auto* right =
        add ? cursiv::ast_cast<elixir::ast::AmpExpr>(add->right) : nullptr;
    REQUIRE(add);
    CHECK(add->op == elixir::ast::Operator::add);
    REQUIRE(left);
    REQUIRE(right);
    REQUIRE(isint(left->operand, "1"));
    CHECK(isint(right->operand, "2"));
  }
  {
    const auto result = cursiv::test::expectCleanParse(parser, "&Kernel.+/2");
    const auto* amp =
        cursiv::ast_cast<elixir::ast::AmpExpr>(expression(result));
    const auto* divide =
        amp ? cursiv::ast_cast<elixir::ast::BinaryExpr>(amp->operand) : nullptr;
    const auto* dot =
        divide ? cursiv::ast_cast<elixir::ast::DotExpr>(divide->left) : nullptr;
    const auto* alias =
        dot ? cursiv::ast_cast<elixir::ast::AliasLit>(dot->target) : nullptr;
    const auto* op =
        dot ? cursiv::ast_cast<elixir::ast::OperatorLit>(dot->member) : nullptr;
    REQUIRE(divide);
    CHECK(divide->op == elixir::ast::Operator::divide);
    REQUIRE(alias);
    CHECK(alias->name == "Kernel");
    REQUIRE(op);
    CHECK(op->text == "+");
    CHECK(isint(divide->right, "2"));
  }
  {
    const auto result = cursiv::test::expectCleanParse(parser, "&1 + &2");
    const auto* add =
        cursiv::ast_cast<elixir::ast::BinaryExpr>(expression(result));
    const auto* left =
        add ? cursiv::ast_cast<elixir::ast::AmpExpr>(add->left) : nullptr;
    const auto* right =
        add ? cursiv::ast_cast<elixir::ast::AmpExpr>(add->right) : nullptr;
    REQUIRE(add);
    CHECK(add->op == elixir::ast::Operator::add);
    REQUIRE(left);
    REQUIRE(right);
    REQUIRE(isint(left->operand, "1"));
    CHECK(isint(right->operand, "2"));
  }
  {
    const auto result = cursiv::test::expectCleanParse(parser, "& 1 + &1");
    const auto* amp =
        cursiv::ast_cast<elixir::ast::AmpExpr>(expression(result));
    const auto* add =
        amp ? cursiv::ast_cast<elixir::ast::BinaryExpr>(amp->operand) : nullptr;
    const auto* right =
        add ? cursiv::ast_cast<elixir::ast::AmpExpr>(add->right) : nullptr;
    REQUIRE(add);
    CHECK(add->op == elixir::ast::Operator::add);
    REQUIRE(isint(add->left, "1"));
    REQUIRE(right);
    CHECK(isint(right->operand, "1"));
  }
  {
    const auto result = cursiv::test::expectCleanParse(parser, "&0x10 + &0b10");
    const auto* add =
        cursiv::ast_cast<elixir::ast::BinaryExpr>(expression(result));
    const auto* left =
        add ? cursiv::ast_cast<elixir::ast::AmpExpr>(add->left) : nullptr;
    const auto* right =
        add ? cursiv::ast_cast<elixir::ast::AmpExpr>(add->right) : nullptr;
    const auto* hex =
        left ? cursiv::ast_cast<elixir::ast::HexLit>(left->operand) : nullptr;
    const auto* binary =
        right ? cursiv::ast_cast<elixir::ast::BinLit>(right->operand) : nullptr;
    REQUIRE(add);
    CHECK(add->op == elixir::ast::Operator::add);
    REQUIRE(hex);
    CHECK(hex->text == "0x10");
    REQUIRE(binary);
    CHECK(binary->text == "0b10");
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, "defmodule(Math, [])");
    const auto* call =
        cursiv::ast_cast<elixir::ast::CallExpr>(expression(result));
    const auto* alias =
        call && call->args.size() == 2
            ? cursiv::ast_cast<elixir::ast::AliasLit>(call->args[0])
            : nullptr;
    const auto* list =
        call && call->args.size() == 2
            ? cursiv::ast_cast<elixir::ast::ListExpr>(call->args[1])
            : nullptr;
    REQUIRE(call);
    REQUIRE(isvar(call->callee, "defmodule"));
    CHECK(call->options.empty());
    REQUIRE(alias);
    CHECK(alias->name == "Math");
    REQUIRE(list);
    CHECK(list->items.empty());
    CHECK(list->keywords.empty());
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, "def(add(a,b), [])");
    const auto* call =
        cursiv::ast_cast<elixir::ast::CallExpr>(expression(result));
    const auto* inner =
        call && call->args.size() == 2
            ? cursiv::ast_cast<elixir::ast::CallExpr>(call->args[0])
            : nullptr;
    const auto* list =
        call && call->args.size() == 2
            ? cursiv::ast_cast<elixir::ast::ListExpr>(call->args[1])
            : nullptr;
    REQUIRE(call);
    REQUIRE(isvar(call->callee, "def"));
    CHECK(call->options.empty());
    REQUIRE(inner);
    REQUIRE(isvar(inner->callee, "add"));
    REQUIRE(inner->args.size() == 2);
    CHECK(inner->options.empty());
    REQUIRE(isvar(inner->args[0], "a"));
    REQUIRE(isvar(inner->args[1], "b"));
    REQUIRE(list);
    CHECK(list->items.empty());
    CHECK(list->keywords.empty());
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, "if(true, do: 1)");
    const auto* call =
        cursiv::ast_cast<elixir::ast::CallExpr>(expression(result));
    const auto* truth =
        call && call->args.size() == 1
            ? cursiv::ast_cast<elixir::ast::BoolLit>(call->args[0])
            : nullptr;
    REQUIRE(call);
    REQUIRE(isvar(call->callee, "if"));
    REQUIRE(truth);
    REQUIRE(truth->value);
    REQUIRE(call->options.size() == 1);
    CHECK(call->options[0]->key == "do");
    CHECK(isint(call->options[0]->value, "1"));
  }
  const auto keys = [&](const auto& options) {
    return options.size() == 3 && options[0]->key == "do" &&
           isint(options[0]->value, "1") && options[1]->key == "else" &&
           isint(options[1]->value, "2") && options[2]->key == "when" &&
           isint(options[2]->value, "3");
  };
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, "f(do: 1, else: 2, when: 3)");
    const auto* call =
        cursiv::ast_cast<elixir::ast::CallExpr>(expression(result));
    REQUIRE(call);
    REQUIRE(isvar(call->callee, "f"));
    CHECK(call->args.empty());
    CHECK(keys(call->options));
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, "[do: 1, else: 2, when: 3]");
    const auto* list =
        cursiv::ast_cast<elixir::ast::ListExpr>(expression(result));
    REQUIRE(list);
    CHECK(list->items.empty());
    CHECK(keys(list->keywords));
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, "%{do: 1, else: 2, when: 3}");
    const auto* map =
        cursiv::ast_cast<elixir::ast::MapExpr>(expression(result));
    REQUIRE(map);
    CHECK(map->entries.empty());
    CHECK(keys(map->keywords));
  }
  for (const auto source : {std::string_view{"Module.if(true, do: 1)"},
                            std::string_view{"Module.def(foo, [])"}}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* call =
        cursiv::ast_cast<elixir::ast::CallExpr>(expression(result));
    const auto* dot =
        call ? cursiv::ast_cast<elixir::ast::DotExpr>(call->callee) : nullptr;
    const auto* target =
        dot ? cursiv::ast_cast<elixir::ast::AliasLit>(dot->target) : nullptr;
    REQUIRE(call);
    REQUIRE(dot);
    REQUIRE(target);
    CHECK(target->name == "Module");
    REQUIRE(
        isvar(dot->member, source == "Module.if(true, do: 1)" ? "if" : "def"));
    if (source == "Module.if(true, do: 1)") {
      const auto* truth =
          call->args.size() == 1
              ? cursiv::ast_cast<elixir::ast::BoolLit>(call->args[0])
              : nullptr;
      REQUIRE(truth);
      REQUIRE(truth->value);
      REQUIRE(call->options.size() == 1);
      CHECK(call->options[0]->key == "do");
      REQUIRE(isint(call->options[0]->value, "1"));
    } else {
      const auto* list =
          call->args.size() == 2
              ? cursiv::ast_cast<elixir::ast::ListExpr>(call->args[1])
              : nullptr;
      REQUIRE(call->args.size() == 2);
      REQUIRE(isvar(call->args[0], "foo"));
      REQUIRE(list);
      CHECK(list->items.empty());
      CHECK(list->keywords.empty());
    }
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(parser, "alias MyApp.{Foo, Bar, Baz}");
    const auto* call =
        cursiv::ast_cast<elixir::ast::CallExpr>(expression(result));
    const auto* dot =
        call && call->args.size() == 1
            ? cursiv::ast_cast<elixir::ast::DotExpr>(call->args[0])
            : nullptr;
    const auto* group =
        dot ? cursiv::ast_cast<elixir::ast::TupleExpr>(dot->member) : nullptr;
    const auto* target =
        dot ? cursiv::ast_cast<elixir::ast::AliasLit>(dot->target) : nullptr;
    REQUIRE(call);
    REQUIRE(isvar(call->callee, "alias"));
    REQUIRE(group);
    REQUIRE(group->items.size() == 3);
    REQUIRE(target);
    CHECK(target->name == "MyApp");
    unsigned i = 0;
    for (const auto name : {std::string_view{"Foo"}, std::string_view{"Bar"},
                            std::string_view{"Baz"}}) {
      const auto* item =
          cursiv::ast_cast<elixir::ast::AliasLit>(group->items[i++]);
      REQUIRE(item);
      CHECK(item->name == name);
    }
  }
  for (const auto source : {std::string_view{"(foo).bar(1)"},
                            std::string_view{"{foo,bar}.baz(1)"}}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* call =
        cursiv::ast_cast<elixir::ast::CallExpr>(expression(result));
    const auto* dot =
        call ? cursiv::ast_cast<elixir::ast::DotExpr>(call->callee) : nullptr;
    REQUIRE(call);
    REQUIRE(dot);
    REQUIRE(call->args.size() == 1);
    REQUIRE(isint(call->args[0], "1"));
    if (source == "(foo).bar(1)") {
      const auto* nested =
          cursiv::ast_cast<elixir::ast::NestedExpr>(dot->target);
      REQUIRE(nested);
      REQUIRE(isvar(nested->inner, "foo"));
      REQUIRE(isvar(dot->member, "bar"));
    } else {
      const auto* tuple = cursiv::ast_cast<elixir::ast::TupleExpr>(dot->target);
      REQUIRE(tuple);
      REQUIRE(tuple->items.size() == 2);
      REQUIRE(isvar(tuple->items[0], "foo"));
      REQUIRE(isvar(tuple->items[1], "bar"));
      REQUIRE(isvar(dot->member, "baz"));
    }
  }
  {
    const auto result = cursiv::test::expectCleanParse(parser, "(&foo/1).(2)");
    const auto* call =
        cursiv::ast_cast<elixir::ast::CallExpr>(expression(result));
    const auto* nested =
        call ? cursiv::ast_cast<elixir::ast::NestedExpr>(call->callee)
             : nullptr;
    const auto* amp =
        nested ? cursiv::ast_cast<elixir::ast::AmpExpr>(nested->inner)
               : nullptr;
    const auto* divide =
        amp ? cursiv::ast_cast<elixir::ast::BinaryExpr>(amp->operand) : nullptr;
    REQUIRE(call);
    REQUIRE(call->dotCall);
    REQUIRE(call->args.size() == 1);
    REQUIRE(isint(call->args[0], "2"));
    REQUIRE(divide);
    CHECK(divide->op == elixir::ast::Operator::divide);
    REQUIRE(isvar(divide->left, "foo"));
    CHECK(isint(divide->right, "1"));
  }
  // The line after `->` is the body; `;` or `end` can leave it empty.
  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "fn a ->\n\n # c\n 1\n b ->; c ->\nend");
    const auto* function =
        cursiv::ast_cast<elixir::ast::AnonFn>(expression(result));
    REQUIRE(function);
    REQUIRE(function->clauses.size() == 3);
    CHECK(function->clauses[0]->body->body.size() == 1);
    CHECK(function->clauses[1]->body->body.empty());
    CHECK(function->clauses[2]->body->body.empty());
  }
  for (const auto source :
       {std::string_view{"fn x ->\n y -> 1 end"},
        std::string_view{"case x do\n a ->\n b -> 1\nend"}}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.diagnostics.empty());
  }
  for (const auto source :
       {std::string_view{""}, std::string_view{"# comment\n"},
        std::string_view{"\n\n"}}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* block = result.valueAs<elixir::ast::Block>();

    REQUIRE(block);
    CHECK(block->body.empty());
  }
}

}  // namespace elixir::tests
