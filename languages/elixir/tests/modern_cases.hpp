#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "elixir/ast.hpp"
namespace elixir_audit {
template <class Language>
void modern_cases(const Language& language) {
  namespace ast = elixir::ast;
  const auto& parser = *language.language.parser;

  struct Case {
    std::string_view name, source;
  };
  constexpr Case valid[] = {
      {"empty", R"AUD()AUD"},
      {"basic", R"AUD(x = 1 + 2
)AUD"},
      {"power", R"AUD(2 ** 3 ** 2
)AUD"},
      {"power-unary", R"AUD(-2 ** 2
)AUD"},
      {"power-right-unary", R"AUD(2 ** -2
)AUD"},
      {"range-step", R"AUD(1..10//2
)AUD"},
      {"range-open", R"AUD(..
)AUD"},
      {"ellipsis", R"AUD(...
)AUD"},
      {"xor", R"AUD(1 ^^^ 2
)AUD"},
      {"operators-eol", R"AUD(a +
 b *
 c
)AUD"},
      {"power-eol", R"AUD(2 **
 3
)AUD"},
      {"unary-eol", R"AUD(not
 true
)AUD"},
      {"assignment-eol", R"AUD(x =
 1
)AUD"},
      {"float-separators", R"AUD(1_000.00_5e+1_0
)AUD"},
      {"float-simple", R"AUD(1.25e3
)AUD"},
      {"quoted-keyword-list", R"AUD(["some key": 1]
)AUD"},
      {"quoted-keyword-call", R"AUD(f("some key": 1)
)AUD"},
      {"quoted-keyword-map", R"AUD(%{"some key": 1}
)AUD"},
      {"tuple-eol", R"AUD({
 1,
 2,
}
)AUD"},
      {"bitstring-eol", R"AUD(<<
 1,
 2
>>
)AUD"},
      {"index-keywords", R"AUD(x[foo: 1, bar: 2]
)AUD"},
      {"index-trailing", R"AUD(x[1,]
)AUD"},
      {"unicode-name", R"AUD(café = 1
)AUD"},
      {"unicode-combining", R"AUD(x́ = 1
)AUD"},
      {"sigil-multiletter", R"AUD(~MY"abc"
)AUD"},
      {"sigil-regex", R"AUD(~r/\d+\w/iu
)AUD"},
      {"sigil-raw", R"AUD(~S/\q/
)AUD"},
      {"atom-power", R"AUD(:**
)AUD"},
      {"atom-xor", R"AUD(:^^^
)AUD"},
      {"atom-ellipsis", R"AUD(:...
)AUD"},
      {"case-inline", R"AUD(case x do 1 -> :one; _ -> :other end
)AUD"},
      {"case-block", R"AUD(case x do
 1 ->
  y = 2
  y + 1
 _ -> :other
end
)AUD"},
      {"case-guard", R"AUD(case x do
 n when n > 0 -> n
 _ -> 0
end
)AUD"},
      {"fn-inline", R"AUD(fn x -> x; y -> y end
)AUD"},
      {"try-after", R"AUD(try do
 1
after
 2
end
)AUD"},
      {"try-sections", R"AUD(try do
 f()
rescue
 _ -> :error
catch
 :exit, _ -> :exit
else
 x -> x
after
 cleanup()
end
)AUD"},
      {"with-else", R"AUD(with {:ok, x} <- f() do
 x
else
 _ -> nil
end
)AUD"},
      {"for-reduce", R"AUD(for x <- [1, 2], reduce: 0 do
 acc -> acc + x
end
)AUD"},
      {"module-dynamic", R"AUD(defmodule name do
 def f(x), do: x
end
)AUD"},
      {"definition-no-parens", R"AUD(def f x, do: x
)AUD"},
      {"nested-call-no-parens", R"AUD(f g x
)AUD"},
      {"nested-call-parenthesized-argument", R"AUD(f g(x)
)AUD"},
      {"definition-guard", R"AUD(def f(x) when is_integer(x), do: x
)AUD"},
      {"call-do", R"AUD(foo 1 do
 2
end
)AUD"},
      {"call-minus", R"AUD(foo -1
)AUD"},
      {"call-minus-spaced", R"AUD(foo - 1
)AUD"},
      {"empty-paren", R"AUD(()
)AUD"},
      {"paren-block", R"AUD((x = 1; x + 1)
)AUD"},
      {"line-continuation", R"AUD(1 + \
 2
)AUD"},
      {"interpolation", R"AUD("a #{1 + 2} b"
)AUD"},
      {"sigil-interpolation", R"AUD(~s|a #{foo("|")} b|x
)AUD"},
      {"sigil-upper-raw-hole", R"AUD(~S|a #{not interpolation} b|
)AUD"},
      {"sigil-upper-digits", R"AUD(~MY2[abc]123
)AUD"},
      {"atom-quoted", R"AUD(:"some key"
)AUD"},
      {"atom-interpolation", R"AUD(:"x#{1 + 2}"
)AUD"},
      {"call-list-space", R"AUD(foo [1, 2]
)AUD"},
      {"index-list-nospace", R"AUD(foo[1]
)AUD"},
      {"not-in-prefix", R"AUD(not x in y
)AUD"},
      {"not-add-prefix", R"AUD(not x + y
)AUD"},
      {"num-minus-tight", R"AUD(1 -2
)AUD"},
      {"call-block-outer", R"AUD(f g x do
 1
end
)AUD"},
      {"nested-body-keyword", R"AUD(f(g do
 1
end)
)AUD"},
      {"fn-paren-params", R"AUD(fn(x, acc) -> x + acc end
)AUD"},
      {"fn-paren-empty", R"AUD(fn () -> 1 end
)AUD"},
      {"fn-paren-guard", R"AUD(fn(x) when x > 0 -> x end
)AUD"},
      {"interpolation-space", R"AUD("#{ 1 }"
)AUD"},
      {"interpolation-comment-leading", R"AUD("#{# comment
 1}"
)AUD"},
      {"sigil-comment-leading", R"AUD(~s|#{# comment
 1}|
)AUD"},
      {"atom-comment-leading", R"AUD(:"#{# comment
 1}"
)AUD"},
      {"string-list", R"AUD([1, "two", 3, :four]
)AUD"},
      {"chars-list", R"AUD([1, ' two ', 3]
)AUD"},
      {"sigil-list", R"AUD([1, ~s| two #{ 2 } |x, 3]
)AUD"},
      {"raw-sigil-list", R"AUD([1, ~S| two |]
)AUD"},
      {"quoted-atom-list", R"AUD([1, :" two ", 3]
)AUD"},
      {"heredoc-list", R"AUD([1, """
 two
 """, 3]
)AUD"},
      {"char-heredoc-list", R"AUD([1, '''
 two
 ''', 3]
)AUD"},
      {"raw-sigil-heredoc-list", R"AUD([1, ~S"""
 two
 """]
)AUD"},
      {"sigil-heredoc-list", R"AUD([1, ~s"""
 #{ 1 }
 """]
)AUD"},
      {"leading-string", R"AUD( " two "
)AUD"},
      {"leading-quoted-atom", R"AUD( :" two "
)AUD"},
      {"dynamic-struct-unquote", R"AUD(%unquote(name){field: 1}
)AUD"},
      {"dynamic-struct-var", R"AUD(%module{field: 1}
)AUD"},
      {"escaped-key", R"AUD(["some\" key": 2]
)AUD"},
      {"interpolated-key", R"AUD(["x#{1}": 2]
)AUD"},
      {"struct-attribute", R"AUD(%@type{field: 1}
)AUD"},
      {"struct-call", R"AUD(%f(){field: 1}
)AUD"},
      {"struct-map-call", R"AUD(%Map.get(m, :type){field: 1}
)AUD"},
      {"struct-module-alias", R"AUD(%__MODULE__.Child{field: 1}
)AUD"},
      {"struct-qualified", R"AUD(%Foo.Bar{field: 1}
)AUD"},
      {"struct-unary", R"AUD(%^type{field: 1}
)AUD"},
      {"struct-update", R"AUD(%Foo{old | field: 1}
)AUD"},
      {"tuple-map-key", R"AUD(%{{1,2} => 3}
)AUD"},
      {"continued-pipe", "a\n|> b()\n# comment\n\n|> c()\n"},
      {"continued-union", "@type t ::\n        :a\n        | :b\n"},
      {"continued-words", "a\nand b\nor c\nin d\nnot in e\nwhen f\n"},
      {"continued-do", "if a\ndo\n 1\nend\n"},
      {"continued-arrow", "fn a\n-> 1 end\n"},
      {"continued-dot", "a\n.b\n.c()\n"},
      {"unary-starts-line", "a\n-b\n+c\n!d\n^e\n&f/1\n<<g>>\n..."},
      {"word-starts-line", "a\nindex\norder\ndone\nnot b\nwhenever\n"},
      {"block-operand", "x = if a do 1 else 2 end |> f()\n"},
      {"block-in-list", "[if a do 1 end, f b do 2 end]\n"},
      {"call-parenthesized-operand", "f (a) && b\nf (a + 1) - 2, c\n"},
      {"member-call-parenthesized", "a.f (b).c\n"},
      {"tuple-keywords", "{a, b: 1, c: 2}\n"},
      {"map-splice", "%{unquote_splicing(a)}\n%S{b | unquote(c)}\n"},
      {"when-keywords", "@spec f(a, b) :: a when a: term, b: var\n"},
      {"type-union-list", "@type t :: [a | b | {c, d}, ...]\n"},
      {"type-function", "@type f :: (a :: b, c | d -> e)\n@type g :: (-> a)\n"},
      {"operator-names", "A.@(b)\n&|>/2\n&@/1\nA.=(b, c)\n"},
      {"upper-key", "f(A: 1)\n[A: 1]\n"},
  };
  for (auto c : valid) {
    auto r = cursiv::test::expectCleanParse(parser, c.source);
    CHECK(cursiv::ast_cast<ast::Block>(r.value));
  }
  auto first = [](const cursiv::ParseResult& r) -> const ast::Expr* {
    auto b = cursiv::ast_cast<ast::Block>(r.value);
    return b && b->body.size() == 1 ? b->body[0] : nullptr;
  };
  auto number = [](const cursiv::AstNode* n, std::string_view s) {
    auto x = cursiv::ast_cast<ast::IntegerLit>(n);
    return x && x->text == s;
  };
  auto name = [](const cursiv::AstNode* n, std::string_view s) {
    auto x = cursiv::ast_cast<ast::VarRef>(n);
    return x && x->name == s;
  };
  // A `do` block belongs to the outermost call without parentheses, and what
  // follows the block to the whole expression.
  {
    auto r = cursiv::test::expectCleanParse(parser, "x = f g y do 1 end\n|> h");
    auto match = cursiv::ast_cast<ast::BinaryExpr>(first(r));
    auto pipe =
        match ? cursiv::ast_cast<ast::BinaryExpr>(match->right) : nullptr;
    auto block =
        pipe ? cursiv::ast_cast<ast::BlockCallExpr>(pipe->left) : nullptr;
    auto call =
        block ? cursiv::ast_cast<ast::CallExpr>(block->callee) : nullptr;
    auto inner = call && call->args.size() == 1
                     ? cursiv::ast_cast<ast::CallExpr>(call->args[0])
                     : nullptr;
    CHECK(match && match->op == ast::Operator::pattern_match && pipe &&
          pipe->op == ast::Operator::pipe_op && name(pipe->right, "h") &&
          call && name(call->callee, "f") && inner && name(inner->callee, "g"));
  }
  {
    auto r = cursiv::test::expectCleanParse(parser, "f (a).b, c: 1");
    auto call = cursiv::ast_cast<ast::CallExpr>(first(r));
    CHECK(call && call->noParens && name(call->callee, "f") &&
          call->args.size() == 1 &&
          cursiv::ast_cast<ast::DotExpr>(call->args[0]) &&
          call->options.size() == 1 && call->options[0]->key == "c");
  }
  {
    auto r = cursiv::test::expectCleanParse(parser, "[a, b | c]");
    auto list = cursiv::ast_cast<ast::ListExpr>(first(r));
    auto tail = list && list->items.size() == 2
                    ? cursiv::ast_cast<ast::BinaryExpr>(list->items[1])
                    : nullptr;
    CHECK(tail && tail->op == ast::Operator::prepend && name(tail->left, "b") &&
          name(tail->right, "c"));
  }
  for (const std::string_view source :
       {"[a\n, b]", "f(a\n, b)", "f (a, b)", "[a:1]", "f(a) b"})
    CHECK(!parser.parse(source, cursiv::kNoCancel).diagnostics.empty());
  {
    auto r = cursiv::test::expectCleanParse(parser, "if x = y do x end");
    auto block = cursiv::ast_cast<ast::BlockCallExpr>(first(r));
    auto call =
        block ? cursiv::ast_cast<ast::CallExpr>(block->callee) : nullptr;
    auto match = call && call->args.size() == 1
                     ? cursiv::ast_cast<ast::BinaryExpr>(call->args[0])
                     : nullptr;
    CHECK(call && name(call->callee, "if") && match &&
          match->op == ast::Operator::pattern_match && name(match->left, "x") &&
          name(match->right, "y"));
  }
  {
    auto r = parser.parse("2 ** 3 ** 2", cursiv::kNoCancel);
    auto b = cursiv::ast_cast<ast::BinaryExpr>(first(r));
    auto left = b ? cursiv::ast_cast<ast::BinaryExpr>(b->left) : nullptr;
    CHECK(b && b->op == ast::Operator::power && left &&
          left->op == ast::Operator::power && number(left->left, "2") &&
          number(left->right, "3") && number(b->right, "2"));
    CHECK(left && left->parent == b && left->left->parent == left &&
          b->right->parent == b);
  }
  {
    auto r = parser.parse("-2 ** 2", cursiv::kNoCancel);
    auto b = cursiv::ast_cast<ast::BinaryExpr>(first(r));
    auto u = b ? cursiv::ast_cast<ast::UnaryExpr>(b->left) : nullptr;
    CHECK(b && b->op == ast::Operator::power && u && u->op == "-" &&
          number(u->operand, "2"));
  }
  {
    auto r = parser.parse("1..10//2", cursiv::kNoCancel);
    auto step = cursiv::ast_cast<ast::BinaryExpr>(first(r));
    auto range = step ? cursiv::ast_cast<ast::BinaryExpr>(step->left) : nullptr;
    CHECK(step && step->op == ast::Operator::range_step && range &&
          range->op == ast::Operator::range && number(range->left, "1") &&
          number(range->right, "10") && number(step->right, "2"));
    CHECK(range && range->parent == step && range->left->parent == range &&
          step->right->parent == step);
  }
  {
    auto r = parser.parse("a +\n b *\n c", cursiv::kNoCancel);
    auto add = cursiv::ast_cast<ast::BinaryExpr>(first(r));
    auto mul = add ? cursiv::ast_cast<ast::BinaryExpr>(add->right) : nullptr;
    CHECK(add && add->op == ast::Operator::add && name(add->left, "a") && mul &&
          mul->op == ast::Operator::multiply && name(mul->left, "b") &&
          name(mul->right, "c"));
  }
  {
    auto r = parser.parse("1_000.00_5e+1_0", cursiv::kNoCancel);
    auto f = cursiv::ast_cast<ast::FloatLit>(first(r));
    CHECK(f && f->text == "1_000.00_5e+1_0");
  }
  {
    auto r = parser.parse("foo -1", cursiv::kNoCancel);
    auto c = cursiv::ast_cast<ast::CallExpr>(first(r));
    auto u = c && c->args.size() == 1
                 ? cursiv::ast_cast<ast::UnaryExpr>(c->args[0])
                 : nullptr;
    CHECK(c && c->noParens && name(c->callee, "foo") && u && u->op == "-" &&
          number(u->operand, "1"));
    CHECK(u && u->parent == c && c->callee->parent == c);
  }
  {
    auto r = parser.parse("foo - 1", cursiv::kNoCancel);
    auto b = cursiv::ast_cast<ast::BinaryExpr>(first(r));
    CHECK(b && b->op == ast::Operator::subtract && name(b->left, "foo") &&
          number(b->right, "1"));
  }
  {
    auto r = parser.parse("1 -2", cursiv::kNoCancel);
    auto b = cursiv::ast_cast<ast::BinaryExpr>(first(r));
    CHECK(b && b->op == ast::Operator::subtract && number(b->left, "1") &&
          number(b->right, "2"));
  }
  {
    auto r = parser.parse("foo [1, 2]", cursiv::kNoCancel);
    auto c = cursiv::ast_cast<ast::CallExpr>(first(r));
    auto l = c && c->args.size() == 1
                 ? cursiv::ast_cast<ast::ListExpr>(c->args[0])
                 : nullptr;
    CHECK(c && name(c->callee, "foo") && l && l->items.size() == 2 &&
          number(l->items[0], "1") && number(l->items[1], "2"));
    auto s = parser.parse("foo[1]", cursiv::kNoCancel);
    auto i = cursiv::ast_cast<ast::IndexExpr>(first(s));
    CHECK(i && name(i->target, "foo") && number(i->index, "1") &&
          i->index->parent == i);
  }
  {
    auto r = parser.parse("[\"some key\": 1]", cursiv::kNoCancel);
    auto l = cursiv::ast_cast<ast::ListExpr>(first(r));
    auto k = l && l->keywords.size() == 1 ? l->keywords[0] : nullptr;
    auto q = k ? k->quotedKey : nullptr;
    CHECK(l && l->items.empty() && q && q->texts.size() == 1 &&
          q->texts[0] == "some key" && q->holes.empty() &&
          number(k->value, "1"));
    CHECK(k && k->parent == l && q && q->parent == k && k->value->parent == k);
  }
  {
    auto r = parser.parse("[1, \"two\", 3, :four]", cursiv::kNoCancel);
    auto l = cursiv::ast_cast<ast::ListExpr>(first(r));
    auto t = l && l->items.size() == 4
                 ? cursiv::ast_cast<ast::StringLit>(l->items[1])
                 : nullptr;
    CHECK(l && l->keywords.empty() && t && t->texts.size() == 1 &&
          t->texts[0] == "two");
  }
  {
    auto r =
        parser.parse("case x do 1 -> :one; _ -> :other end", cursiv::kNoCancel);
    auto c = cursiv::ast_cast<ast::BlockCallExpr>(first(r));
    auto call = c ? cursiv::ast_cast<ast::CallExpr>(c->callee) : nullptr;
    auto b = c && c->block ? c->block->body : nullptr;
    auto one = b && b->body.size() == 2
                   ? cursiv::ast_cast<ast::ClauseExpr>(b->body[0])
                   : nullptr;
    auto other = b && b->body.size() == 2
                     ? cursiv::ast_cast<ast::ClauseExpr>(b->body[1])
                     : nullptr;
    CHECK(call && name(call->callee, "case") && call->args.size() == 1 &&
          name(call->args[0], "x") && one && one->params.size() == 1 &&
          number(one->params[0], "1") && other && other->params.size() == 1 &&
          name(other->params[0], "_"));
    auto a = one && one->body && one->body->body.size() == 1
                 ? cursiv::ast_cast<ast::AtomLit>(one->body->body[0])
                 : nullptr;
    auto z = other && other->body && other->body->body.size() == 1
                 ? cursiv::ast_cast<ast::AtomLit>(other->body->body[0])
                 : nullptr;
    CHECK(a && a->text == "one" && z && z->text == "other");
    CHECK(other && other->parent == b && b->parent == c->block &&
          c->block->parent == c && c->callee->parent == c &&
          other->params[0]->parent == other && other->body->parent == other);
  }
  {
    auto r = parser.parse("case x do\n 1 ->\n y = 2\n y + 1\n _ -> :other\nend",
                          cursiv::kNoCancel);
    auto c = cursiv::ast_cast<ast::BlockCallExpr>(first(r));
    auto b = c && c->block ? c->block->body : nullptr;
    auto clause = b && b->body.size() == 2
                      ? cursiv::ast_cast<ast::ClauseExpr>(b->body[0])
                      : nullptr;
    auto assign = clause && clause->body && clause->body->body.size() == 2
                      ? cursiv::ast_cast<ast::BinaryExpr>(clause->body->body[0])
                      : nullptr;
    auto add = clause && clause->body && clause->body->body.size() == 2
                   ? cursiv::ast_cast<ast::BinaryExpr>(clause->body->body[1])
                   : nullptr;
    CHECK(assign && assign->op == ast::Operator::pattern_match &&
          name(assign->left, "y") && number(assign->right, "2") && add &&
          add->op == ast::Operator::add && name(add->left, "y") &&
          number(add->right, "1"));
  }
  {
    auto r = parser.parse(
        "try do\n f()\nrescue\n _ -> :error\ncatch\n :exit, _ -> :exit\nelse\n "
        "x -> x\nafter\n cleanup()\nend",
        cursiv::kNoCancel);
    auto c = cursiv::ast_cast<ast::BlockCallExpr>(first(r));
    auto b = c ? c->block : nullptr;
    CHECK(c && name(c->callee, "try") && b && b->sections.size() == 4 &&
          b->sections[0]->kind == "rescue" && b->sections[1]->kind == "catch" &&
          b->sections[2]->kind == "else" && b->sections[3]->kind == "after");
    auto catcher =
        b && b->sections.size() == 4 ? b->sections[1]->body : nullptr;
    auto clause = catcher && catcher->body.size() == 1
                      ? cursiv::ast_cast<ast::ClauseExpr>(catcher->body[0])
                      : nullptr;
    auto atom = clause && clause->params.size() == 2
                    ? cursiv::ast_cast<ast::AtomLit>(clause->params[0])
                    : nullptr;
    CHECK(atom && atom->text == "exit" && name(clause->params[1], "_"));
    CHECK(clause && clause->parent == catcher &&
          catcher->parent == b->sections[1] && b->sections[1]->parent == b);
  }
  {
    auto r = parser.parse("for x <- [1, 2], reduce: 0 do\n acc -> acc + x\nend",
                          cursiv::kNoCancel);
    auto c = cursiv::ast_cast<ast::BlockCallExpr>(first(r));
    auto f = c ? cursiv::ast_cast<ast::CallExpr>(c->callee) : nullptr;
    CHECK(f && name(f->callee, "for") && f->args.size() == 1 &&
          f->options.size() == 1 && f->options[0]->key == "reduce" &&
          number(f->options[0]->value, "0") && c->block && c->block->body &&
          c->block->body->body.size() == 1);
  }
  {
    auto r = parser.parse("defmodule name do\n def f(x), do: x\nend",
                          cursiv::kNoCancel);
    auto c = cursiv::ast_cast<ast::BlockCallExpr>(first(r));
    auto f = c ? cursiv::ast_cast<ast::CallExpr>(c->callee) : nullptr;
    CHECK(f && name(f->callee, "defmodule") && f->args.size() == 1 &&
          name(f->args[0], "name"));
    auto def =
        c && c->block && c->block->body && c->block->body->body.size() == 1
            ? cursiv::ast_cast<ast::CallExpr>(c->block->body->body[0])
            : nullptr;
    auto head = def && def->args.size() == 1
                    ? cursiv::ast_cast<ast::CallExpr>(def->args[0])
                    : nullptr;
    CHECK(def && name(def->callee, "def") && head && name(head->callee, "f") &&
          head->args.size() == 1 && name(head->args[0], "x") &&
          def->options.size() == 1 && def->options[0]->key == "do" &&
          name(def->options[0]->value, "x"));
  }
  {
    auto r = parser.parse("~MY2[abc]123", cursiv::kNoCancel);
    auto s = cursiv::ast_cast<ast::SigilLit>(first(r));
    CHECK(s && s->name == "MY2" && s->delimiter == "[" &&
          s->modifiers == "123" && s->texts.size() == 1 &&
          s->texts[0] == "abc" && s->holes.empty());
  }
  {
    auto r = parser.parse("~s|a #{foo(\"|\")} b|x", cursiv::kNoCancel);
    auto s = cursiv::ast_cast<ast::SigilLit>(first(r));
    auto hole = s && s->holes.size() == 1
                    ? cursiv::ast_cast<ast::Block>(s->holes[0])
                    : nullptr;
    auto f = hole && hole->body.size() == 1
                 ? cursiv::ast_cast<ast::CallExpr>(hole->body[0])
                 : nullptr;
    auto t = f && f->args.size() == 1
                 ? cursiv::ast_cast<ast::StringLit>(f->args[0])
                 : nullptr;
    CHECK(s && s->name == "s" && s->modifiers == "x" && s->texts.size() == 2 &&
          s->texts[0] == "a " && s->texts[1] == " b" && t &&
          t->texts.size() == 1 && t->texts[0] == "|");
    CHECK(t && t->parent == f && f->parent == hole && hole->parent == s);
  }
  {
    auto r = parser.parse(":\"x#{1 + 2}\"", cursiv::kNoCancel);
    auto s = cursiv::ast_cast<ast::QuotedAtomLit>(first(r));
    auto h = s && s->holes.size() == 1
                 ? cursiv::ast_cast<ast::Block>(s->holes[0])
                 : nullptr;
    auto a = h && h->body.size() == 1
                 ? cursiv::ast_cast<ast::BinaryExpr>(h->body[0])
                 : nullptr;
    CHECK(s && s->texts.size() == 2 && s->texts[0] == "x" &&
          s->texts[1].empty() && a && a->op == ast::Operator::add &&
          number(a->left, "1") && number(a->right, "2"));
  }
  {
    auto r = parser.parse("not x in y", cursiv::kNoCancel);
    auto u = cursiv::ast_cast<ast::UnaryExpr>(first(r));
    auto b = u ? cursiv::ast_cast<ast::BinaryExpr>(u->operand) : nullptr;
    CHECK(u && u->op == "not" && b && b->op == ast::Operator::in_ &&
          name(b->left, "x") && name(b->right, "y"));
  }
  {
    auto r = parser.parse("fn(x, acc) -> x + acc end", cursiv::kNoCancel);
    auto f = cursiv::ast_cast<ast::AnonFn>(first(r));
    auto c = f && f->clauses.size() == 1 ? f->clauses[0] : nullptr;
    auto a = c && c->body && c->body->body.size() == 1
                 ? cursiv::ast_cast<ast::BinaryExpr>(c->body->body[0])
                 : nullptr;
    CHECK(c && c->params.size() == 2 && name(c->params[0], "x") &&
          name(c->params[1], "acc") && a && a->op == ast::Operator::add &&
          name(a->left, "x") && name(a->right, "acc"));
    CHECK(c && c->parent == f && c->params.size() == 2 &&
          c->params[0]->parent == c && c->params[1]->parent == c && c->body &&
          c->body->parent == c && a && a->parent == c->body);
  }
  {
    auto r = parser.parse("fn () -> 1 end", cursiv::kNoCancel);
    auto f = cursiv::ast_cast<ast::AnonFn>(first(r));
    auto c = f && f->clauses.size() == 1 ? f->clauses[0] : nullptr;
    CHECK(c && c->params.empty() && c->body && c->body->body.size() == 1 &&
          number(c->body->body[0], "1"));
  }
  {
    auto r = parser.parse("fn(x) when x > 0 -> x end", cursiv::kNoCancel);
    auto f = cursiv::ast_cast<ast::AnonFn>(first(r));
    auto c = f && f->clauses.size() == 1 ? f->clauses[0] : nullptr;
    auto g = c ? cursiv::ast_cast<ast::BinaryExpr>(c->guard) : nullptr;
    CHECK(c && c->params.size() == 1 && name(c->params[0], "x") && g &&
          g->op == ast::Operator::greater && name(g->left, "x") &&
          number(g->right, "0") && g->parent == c);
  }
  for (std::string_view source :
       {"\"#{# comment\n 1}\"", "~s|#{# comment\n 1}|",
        ":\"#{# comment\n 1}\""}) {
    auto r = parser.parse(source, cursiv::kNoCancel);
    const auto* owner = first(r);
    const ast::Block* h = nullptr;
    if (auto x = cursiv::ast_cast<ast::StringLit>(owner);
        x && x->holes.size() == 1)
      h = cursiv::ast_cast<ast::Block>(x->holes[0]);
    if (auto x = cursiv::ast_cast<ast::SigilLit>(owner);
        x && x->holes.size() == 1)
      h = cursiv::ast_cast<ast::Block>(x->holes[0]);
    if (auto x = cursiv::ast_cast<ast::QuotedAtomLit>(owner);
        x && x->holes.size() == 1)
      h = cursiv::ast_cast<ast::Block>(x->holes[0]);
    CHECK(h && h->body.size() == 1 && number(h->body[0], "1"));
    CHECK(h && h->parent == owner && h->body.size() == 1 &&
          h->body[0]->parent == h);
  }
  for (std::string_view source : {"  \" two \"", "  ' two '", "  ~s| two |",
                                  "  ~S| two |", "  :\" two \""}) {
    auto r = cursiv::test::expectCleanParse(parser, source, source);
    const auto* owner = first(r);
    bool text = false;
    const auto inspect = [&](const auto* x) {
      return x && x->texts.size() == 1 && x->texts[0] == " two " &&
             x->holes.empty();
    };
    if (auto x = cursiv::ast_cast<ast::StringLit>(owner)) text = inspect(x);
    if (auto x = cursiv::ast_cast<ast::CharlistLit>(owner)) text = inspect(x);
    if (auto x = cursiv::ast_cast<ast::SigilLit>(owner)) text = inspect(x);
    if (auto x = cursiv::ast_cast<ast::QuotedAtomLit>(owner)) text = inspect(x);
    CHECK(text);
    CHECK(owner && owner->parent == r.value);
  }
  for (std::string_view source :
       {"  \"\"\"\n two\n \"\"\"", "  '''\n two\n '''",
        "  ~S\"\"\"\n two\n \"\"\""}) {
    auto r = cursiv::test::expectCleanParse(parser, source, source);
    const auto* owner = first(r);
    bool text = false;
    const auto inspect = [&](const auto* x) {
      return x && x->texts.size() == 1 && x->texts[0] == "\n two\n " &&
             x->holes.empty();
    };
    if (auto x = cursiv::ast_cast<ast::MultiStringLit>(owner))
      text = inspect(x);
    if (auto x = cursiv::ast_cast<ast::MultiCharlistLit>(owner))
      text = inspect(x);
    if (auto x = cursiv::ast_cast<ast::SigilLit>(owner)) text = inspect(x);
    CHECK(text);
    CHECK(owner && owner->parent == r.value);
  }
  {
    auto r = parser.parse("%unquote(name){field: 1}", cursiv::kNoCancel);
    auto m = cursiv::ast_cast<ast::MapExpr>(first(r));
    auto c = m ? cursiv::ast_cast<ast::CallExpr>(m->structType) : nullptr;
    CHECK(c && name(c->callee, "unquote") && c->args.size() == 1 &&
          name(c->args[0], "name") && m->keywords.size() == 1 &&
          m->keywords[0]->key == "field" && number(m->keywords[0]->value, "1"));
    CHECK(c && c->parent == m && c->args.size() == 1 &&
          c->args[0]->parent == c && m->keywords.size() == 1 &&
          m->keywords[0]->parent == m);
  }
  {
    auto r = parser.parse("%Foo{old | field: 1}", cursiv::kNoCancel);
    auto m = cursiv::ast_cast<ast::MapExpr>(first(r));
    auto a = m ? cursiv::ast_cast<ast::AliasLit>(m->structType) : nullptr;
    CHECK(a && a->name == "Foo" && name(m->base, "old") &&
          m->keywords.size() == 1 && number(m->keywords[0]->value, "1"));
    CHECK(a && a->parent == m && m->base && m->base->parent == m);
  }
  {
    auto r = parser.parse("%Foo.Bar{field: 1}", cursiv::kNoCancel);
    auto m = cursiv::ast_cast<ast::MapExpr>(first(r));
    auto d = m ? cursiv::ast_cast<ast::DotExpr>(m->structType) : nullptr;
    auto a = d ? cursiv::ast_cast<ast::AliasLit>(d->target) : nullptr;
    auto b = d ? cursiv::ast_cast<ast::AliasLit>(d->member) : nullptr;
    CHECK(a && a->name == "Foo" && b && b->name == "Bar");
    CHECK(d && d->parent == m && a && a->parent == d && b && b->parent == d);
  }
  {
    auto r = parser.parse("[\"x#{1}\": 2]", cursiv::kNoCancel);
    auto l = cursiv::ast_cast<ast::ListExpr>(first(r));
    auto k = l && l->keywords.size() == 1 ? l->keywords[0] : nullptr;
    auto q = k ? k->quotedKey : nullptr;
    auto h = q && q->holes.size() == 1
                 ? cursiv::ast_cast<ast::Block>(q->holes[0])
                 : nullptr;
    CHECK(q && q->texts.size() == 2 && q->texts[0] == "x" &&
          q->texts[1].empty() && h && h->body.size() == 1 &&
          number(h->body[0], "1") && number(k->value, "2"));
    CHECK(k && k->parent == l && q && q->parent == k && h && h->parent == q &&
          h->body.size() == 1 && h->body[0]->parent == h);
  }
  // Elixir 1.18.4 tokenizer special atoms and parser @ precedence.
  for (std::string_view source : {"loop(%{})", "loop({})", "loop(<<>>)",
                                  "Task.start_link(fn -> loop(%{}) end)"}) {
    const auto r = cursiv::test::expectCleanParse(parser, source, source);

    bool empty = false;
    for (const auto* node : r.nodes()) {
      if (const auto* map = cursiv::ast_cast<ast::MapExpr>(node))
        empty |= map->entries.empty() && map->keywords.empty() && !map->base &&
                 !map->structType;
      if (const auto* tuple = cursiv::ast_cast<ast::TupleExpr>(node))
        empty |= tuple->items.empty();
      if (const auto* bits = cursiv::ast_cast<ast::BitstringExpr>(node))
        empty |= bits->items.empty();
    }
    CHECK(empty);
  }
  for (std::string_view spelling : {"<<>>", "%{}", "%", "{}", "..//", "~~~"}) {
    const std::string source = "f(" + std::string(spelling) + ": 1)";
    const auto r = cursiv::test::expectCleanParse(parser, source, source);
    const auto* call = cursiv::ast_cast<ast::CallExpr>(first(r));
    CHECK(call && call->options.size() == 1 &&
          call->options[0]->key == spelling &&
          number(call->options[0]->value, "1"));
  }
  for (std::string_view spelling : {"<<>>", "%{}", "%", "{}", "..//", "~~~"}) {
    const std::string source = ":" + std::string(spelling);
    const auto r = cursiv::test::expectCleanParse(parser, source, source);
    const auto* atom = cursiv::ast_cast<ast::AtomLit>(first(r));
    CHECK(atom && atom->text == spelling);
  }
  {
    const auto r = cursiv::test::expectCleanParse(parser, "@settings.value");
    const auto* dot = cursiv::ast_cast<ast::DotExpr>(first(r));
    const auto* attribute =
        dot ? cursiv::ast_cast<ast::AtExpr>(dot->target) : nullptr;
    CHECK(attribute && name(attribute->operand, "settings") &&
          name(dot->member, "value"));
  }
  {
    const auto r = cursiv::test::expectCleanParse(parser, "@settings[:value]");
    const auto* index = cursiv::ast_cast<ast::IndexExpr>(first(r));
    const auto* attribute =
        index ? cursiv::ast_cast<ast::AtExpr>(index->target) : nullptr;
    CHECK(attribute && name(attribute->operand, "settings"));
  }
  {
    const auto r = cursiv::test::expectCleanParse(parser, "@name()");
    const auto* attribute = cursiv::ast_cast<ast::AtExpr>(first(r));
    const auto* call = attribute
                           ? cursiv::ast_cast<ast::CallExpr>(attribute->operand)
                           : nullptr;
    CHECK(call && name(call->callee, "name") && call->args.empty());
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(parser, "@service URI.parse(x)");
    auto attribute = cursiv::ast_cast<ast::AtExpr>(first(r));
    auto call = attribute ? cursiv::ast_cast<ast::CallExpr>(attribute->operand)
                          : nullptr;
    auto arg = call && call->args.size() == 1
                   ? cursiv::ast_cast<ast::CallExpr>(call->args[0])
                   : nullptr;
    CHECK(call && name(call->callee, "service") && arg &&
          arg->args.size() == 1 && name(arg->args[0], "x"));
  }
  auto validate = [&](std::string source, std::string_view code,
                      unsigned expected) {
    cursiv::Document d(cursiv::TextDocument::create(
        "file:///audit.ex", "elixir", 0, std::move(source)));
    d.language = &language.language;
    d.parseResult = parser.parse(d.textDocument().getText(), cursiv::kNoCancel);
    CHECK(d.parseResult.accepted && !d.parseRecovered());
    if (d.parseResult.value) d.parseResult.value->parent = &d;
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            d, cursiv::kNoCancel);
    unsigned count = 0;
    for (const auto& x : diagnostics)
      if (x.code && x.code->isString() && x.code->string() == code) ++count;
    CHECK(count == expected);
  };
  validate("1//2", "elixir.range-step", 1);
  validate("1..9//2", "elixir.range-step", 0);
  validate("f(foo: 1, 2)", "elixir.keyword-order", 1);
  validate("[foo: 1, 2]", "elixir.keyword-order", 1);
  validate("%{foo: 1, 2 => 3}", "elixir.keyword-order", 1);
  validate("{1, foo: 1, 2}", "elixir.keyword-order", 1);
  validate("{foo: 1}", "elixir.keyword-tuple", 1);
  validate("{1, foo: 1}", "elixir.keyword-tuple", 0);
  validate("\"\"\"inline\n\"\"\"", "elixir.heredoc-header", 1);
  validate("'''inline\n'''", "elixir.heredoc-header", 1);
  validate("~S\"\"\"inline\n\"\"\"", "elixir.heredoc-header", 1);
  validate("\"\"\"\rbody\n\"\"\"", "elixir.heredoc-header", 1);
  validate("\"\"\"\nvalid\n\"\"\"", "elixir.heredoc-header", 0);
}
}  // namespace elixir_audit
