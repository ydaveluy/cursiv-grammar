#pragma once
#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "erlang/ast.hpp"
namespace port_audit_cases {
inline void run(const cursiv::Parser& parser) {
  for (
      const std::string& source : {
          std::string("-module(audit_andalso_assoc).\nf(A,B,C)->A andalso B "
                      "andalso C.\n"),
          std::string("-module(audit_attribute_prefix).\n-special(foo).\n-"
                      "callback_extra(bar).\nf()->ok.\n"),
          std::string("-module(audit_char_newline).\nf()->$\n.\n"),
          std::string("-module(audit_chars).\nf()->[$😄,$\\x{1f600},$\\x41,$"
                      "\\101,$\\1,$\\^A].\n"),
          std::string("-module(audit_comment_cr).\nf()->ok. % "
                      "comment\rf()->not_a_function.\n"),
          std::string("\n"),
          std::string("-module(audit_macros).\n-define(DOUBLE(X),(X+X)).\nf()->"
                      "{?MODULE,?DOUBLE(2)}.\n"),
          std::string("-module(audit_map_comprehension).\nf(M)->#{K=>V+1 || "
                      "K:=V <- M}.\n"),
          std::string("-module(audit_maybe).\nf(F)->maybe {ok,X} ?= F(), X+1 "
                      "else error -> 0; _ -> -1 end.\n"),
          std::string("-module(audit_numbers).\nf()->{1_000,16#ff_ff,1_000.0_"
                      "1e+1_2,16#ff.ff#e+2}.\n"),
          std::string(
              "-module(audit_orelse_assoc).\nf(A,B,C)->A orelse B orelse C.\n"),
          std::string("-module(audit_pp_empty).\n-define(FLAG,true).\n-ifdef("
                      "FLAG).\nf()->true.\n-else.\nf()->false.\n-endif.\n"),
          std::string("-module(audit_sigil_delims).\nf()->{~s(abc),~s[abc],~s<"
                      "abc>,~s|abc|,~s#abc#,~s`abc`,~s'abc'}.\n"),
          std::string("-module(audit_sigil_triple).\nf()->~s\"\"\"\n  "
                      "hello\\n\n  \"\"\".\n"),
          std::string("-module(audit_sigil_verbatim).\nf()->{~S\"ends\\\",~B/"
                      "ends\\/,~s\"escaped\\\"quote\"}.\n"),
          std::string("-module(audit_sigils).\nf()->{~s\"hello\\n\",~S/"
                      "hello\\n/,~b{hello},~\"hello\"}.\n"),
          std::string("-module(audit_spec_spacing).\n- spec f() -> "
                      "integer().\nf()->1.\n"),
          std::string(
              "-module(audit_strict_binary).\nf(B)->[X || <<X>> <:= B].\n"),
          std::string("-module(audit_strict_list).\nf(L)->[X || X <:- L].\n"),
          std::string("-module(audit_strict_map).\nf(M)->[K || K:=V <:- M].\n"),
          std::string("-module(audit_string_four_quotes).\nf()->\"\"\"\"\n  "
                      "hello \"\"\" world\n  \"\"\"\".\n"),
          std::string("-module(audit_string_triple).\nf()->\"\"\"\n  hello\n  "
                      "\"\"\".\n"),
          std::string("-module(audit_stringify).\n-define(TEXT(X),??X).\nf()->?"
                      "TEXT(a+b).\n"),
          std::string("-module(audit_subtract).\nf()->1-2, 1.5-2.0, -3.\n"),
          std::string("-module(audit_triple_mid_quotes).\nf()->\"\"\"\n  mid "
                      "\"\"\" quotes\n  \"\"\".\n"),
          std::string(
              "-module(audit_triple_raw).\nf()->\"\"\"\n  raw\\n\n  \"\"\".\n"),
          std::string("-module(audit_whitespace).\nf() ->ok.\n"),
          std::string(
              "-module(audit_zip).\nf(L,R)->[{X,Y} || X <- L && Y <- R].\n"),
      }) {
    cursiv::test::expectCleanParse(parser, source, source);
  }
  auto body = [&](const std::string& source, auto check) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* forms = result.template valueAs<erlang::ast::Forms>();
    REQUIRE(forms);
    for (const auto& form : forms->forms)
      if (const auto* fn = std::get_if<erlang::ast::FunctionDecl*>(&form)) {
        check((*fn)->clauses[0]->body);
        return;
      }
    CHECK(!"function AST expected");
  };
  using namespace erlang::ast;
  body("f(A,B,C)->1-2,1.5-2.0,-3,A andalso B andalso C,A orelse B orelse C.",
       [&](const auto& b) {
         REQUIRE(b.size() == 5);
         const auto* first = cursiv::ast_cast<BinaryExpr>(b[0]);
         const auto* second = cursiv::ast_cast<BinaryExpr>(b[1]);
         CHECK(first && second && first->op == Operator::sub &&
               second->op == Operator::sub);
         CHECK(cursiv::ast_cast<UnaryExpr>(b[2]));
         for (int i : {3, 4}) {
           const auto* top = cursiv::ast_cast<BinaryExpr>(b[i]);
           CHECK(top && cursiv::ast_cast<BinaryExpr>(top->right) &&
                 !cursiv::ast_cast<BinaryExpr>(top->left));
         }
       });
  body(
      "f(M,L,R,B)->#{K=>V || K:=V <- M},[X || X <:- L],[X || <<X>> <:= "
      "B],[{X,Y} || X<-L && Y<-R].",
      [&](const auto& b) {
        REQUIRE(b.size() == 4);
        const auto* map = cursiv::ast_cast<MapCompr>(b[0]);
        const auto* list = cursiv::ast_cast<ListCompr>(b[1]);
        const auto* bin = cursiv::ast_cast<ListCompr>(b[2]);
        const auto* zip = cursiv::ast_cast<ListCompr>(b[3]);
        const auto* mq = map && map->quals.size() == 1
                             ? cursiv::ast_cast<LcClause>(map->quals[0])
                             : nullptr;
        CHECK(map && map->head && mq && mq->mapValue && mq->op == "<-");
        const auto* lq = list && list->quals.size() == 1
                             ? cursiv::ast_cast<LcClause>(list->quals[0])
                             : nullptr;
        const auto* bq = bin && bin->quals.size() == 1
                             ? cursiv::ast_cast<LcClause>(bin->quals[0])
                             : nullptr;
        CHECK(lq && lq->op == "<:-" && bq && bq->op == "<:=");
        const auto* zq = zip && zip->quals.size() == 1
                             ? cursiv::ast_cast<ZipQualifier>(zip->quals[0])
                             : nullptr;
        CHECK(zq && zq->generators.size() == 2 &&
              zq->generators[0]->op == "<-");
      });
  body("f(F)->maybe {ok,X}?=F(),X else error->0; _ -> -1 end.",
       [&](const auto& b) {
         const auto* m =
             b.empty() ? nullptr : cursiv::ast_cast<MaybeExpr>(b[0]);
         CHECK(m && m->body.size() == 2 &&
               cursiv::ast_cast<MaybeMatch>(m->body[0]) && m->hasElse &&
               m->elseClauses.size() == 2);
       });
  body("f()->?MODULE,?DOUBLE(2),??Arg,~S|raw\\n|,\"a\" \"b\".",
       [&](const auto& b) {
         REQUIRE(b.size() == 5);
         const auto* macro = cursiv::ast_cast<MacroExpr>(b[0]);
         const auto* call = cursiv::ast_cast<Call>(b[1]);
         const auto* stringify = cursiv::ast_cast<MacroExpr>(b[2]);
         const auto* sigil = cursiv::ast_cast<SigilLit>(b[3]);
         const auto* strings = cursiv::ast_cast<StringLit>(b[4]);
         CHECK(macro && macro->name == "MODULE" && call &&
               call->args.size() == 1 &&
               cursiv::ast_cast<MacroExpr>(call->target));
         CHECK(stringify && stringify->stringify && stringify->name == "Arg");
         CHECK(sigil && sigil->spelling == "~S|raw\\n|");
         CHECK(strings && strings->parts.size() == 2 &&
               strings->parts[0] == "\"a\"" && strings->parts[1] == "\"b\"");
       });
  body("f()->\"\"\"\n  mid \"\"\" quotes\n  \"\"\".", [&](const auto& b) {
    const auto* str =
        b.size() == 1 ? cursiv::ast_cast<StringLit>(b[0]) : nullptr;
    CHECK(str && str->parts.size() == 1 &&
          str->parts[0].find("mid \"\"\" quotes") != std::string_view::npos);
  });
  {
    const std::string source = "f()->ok. % comment\rf()->not_a_function.\n";
    const auto result = parser.parse(source, cursiv::kNoCancel);
    const auto* forms = result.template valueAs<Forms>();
    CHECK(forms && forms->forms.size() == 1);
  }
}
}  // namespace port_audit_cases
