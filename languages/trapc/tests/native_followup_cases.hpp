#pragma once
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "trapc/ast.hpp"

namespace trapc_followup {
template <class Language>
void run(const Language& language) {
  struct Case {
    const char* name;
    std::string_view source;
    bool accepted;
  };
  const Case cases[] = {
      {"enum-fixed", R"TC(enum E : unsigned int { A=1 }; enum E e;)TC", true},
      {"enum-forward",
       R"TC(enum E : unsigned int; enum E : unsigned int { A };)TC", true},
      {"enum-missing-colon", R"TC(enum E unsigned int { A };)TC", false},
      {"enum-plain", R"TC(enum E { A, B=2 }; enum E e;)TC", true},
      {"static-assert-file", R"TC(static_assert(1);)TC", true},
      {"static-assert-block",
       R"TC(int f(void) { static_assert(1); return 1; })TC", true},
      {"static-assert-legacy",
       R"TC(int f(void) { _Static_assert(1,"yes"); return 1; })TC", true},
      {"hex-float-integer", R"TC(double x=0x1p2;)TC", true},
      {"hex-float-trailing", R"TC(double x=0X1.P+3;)TC", true},
      {"hex-float-leading", R"TC(double x=0x.8p-1;)TC", true},
      {"hex-float-suffix", R"TC(float x=0x1.2p-3f;)TC", true},
      {"hex-float-no-exponent", R"TC(double x=0x1.2;)TC", false},
      {"hex-float-empty", R"TC(double x=0xp1;)TC", false},
      {"hex-float-empty-exponent", R"TC(double x=0x1p;)TC", false},
      {"char-u8", R"TC(unsigned char c=u8'a';)TC", true},
      {"char-multichar", R"TC(int c='ab';)TC", true},
      {"string-escape-good", R"TC(char* s="a\n\x41";)TC", true},
      {"string-escape-bad", R"TC(char* s="a\q";)TC", false},
      {"char-escape-bad", R"TC(int c='\q';)TC", false},
      {"keyword-return", R"TC(int return;)TC", false},
      {"keyword-if", R"TC(int if;)TC", false},
      {"keyword-true", R"TC(int true;)TC", false},
      {"keyword-alignof", R"TC(int alignof;)TC", false},
      {"keyword-prefix", R"TC(int returning;)TC", true},
      {"ordinary-cast", R"TC(typedef int T; int f(int n) { return (T)n; })TC",
       true},
      {"function-pointer", R"TC(int (*f)(int);)TC", true},
      {"designators", R"TC(struct S {int n;}; struct S x={.n=3};)TC", true},
      {"trailing-comma", R"TC(int a[]={1,};)TC", true},
      {"lone-comma", R"TC(int a[]={,};)TC", false},
  };

  for (const auto& test : cases) {
    const auto result =
        language.language.parser->parse(test.source, cursiv::kNoCancel);
    const bool clean = result.accepted && !result.cst().recovered() &&
                       result.diagnostics.empty() && result.value;
    CHECK(clean == test.accepted);
  }
  constexpr std::string_view source = R"TC(enum E : unsigned int { A=1 };
static_assert(1);
int f(void) { static_assert(1,"yes"); double h=0x1p2; unsigned char c=u8'a'; return A; }
)TC";
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  namespace ast = trapc::ast;
  unsigned assertions = 0;
  bool underlying = false, hex = false, character = false;
  for (const auto* node : result.nodes()) {
    if (cursiv::ast_cast<ast::StaticAssertItem>(node)) ++assertions;
    if (const auto* e = cursiv::ast_cast<ast::EnumType>(node)) {
      const auto* type =
          e->underlying
              ? cursiv::ast_cast<ast::BuiltinType>(e->underlying->type)
              : nullptr;
      underlying |= type && type->keywords.size() == 2 &&
                    type->keywords[0] == "unsigned" &&
                    type->keywords[1] == "int";
    }
    if (const auto* f = cursiv::ast_cast<ast::FloatLit>(node))
      hex |= f->text == "0x1p2";
    if (const auto* c = cursiv::ast_cast<ast::CharLit>(node))
      character |= c->text == "u8'a'";
  }
  std::unordered_set<const cursiv::AstNode*> seen;
  auto walk = [&](auto&& self, const cursiv::AstNode& node) -> void {
    const bool first = seen.insert(&node).second;
    CHECK(first);
    if (!first) return;
    language.language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          CHECK(child.parent == &node);
          CHECK(result.cst().contains(node.cstNodeId, child.cstNodeId));
          self(self, child);
        });
  };
  if (result.value) walk(walk, *result.value);
  CHECK(assertions == 2);
  CHECK(underlying);
  CHECK(hex);
  CHECK(character);
  CHECK(seen.size() == result.nodes().size());
  // The proposal's trap syntax is separate from the common-C compiler oracle.
  const auto trap = cursiv::test::expectCleanParse(
      *language.language.parser,
      "int f(void) { int x=1; trap { return 1; } return x; }");
  bool body = false;
  for (const auto* node : trap.nodes())
    if (const auto* t = cursiv::ast_cast<ast::TrapStmt>(node))
      body |= t->body && t->body->parent == t;
  CHECK(body);
}
}  // namespace trapc_followup
