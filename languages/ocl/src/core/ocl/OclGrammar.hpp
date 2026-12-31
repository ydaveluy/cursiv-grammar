#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "ocl/ast.hpp"

namespace ocl {

// STRING1_LITERAL and STRING2_LITERAL share one escape grammar: strip the
// surrounding quote, then decode \b\t\n\f\r\"\'\\ , octal and \uXXXX.
inline constexpr auto unescape = [](std::string_view t) {
  using Result = cursiv::ConversionResult<std::string>;
  if (t.size() < 2 || (t.front() != '\'' && t.front() != '"') ||
      t.back() != t.front())
    return Result::err("A string literal needs matching quotes.");
  const std::string_view body = t.substr(1, t.size() - 2);
  if (body.find('\\') == std::string_view::npos)
    return Result::ok(std::string(body));
  std::string out;
  out.reserve(body.size());
  for (std::size_t i = 0; i < body.size(); ++i) {
    if (body[i] != '\\') {
      out += body[i];
      continue;
    }
    if (i + 1 == body.size()) return Result::err("Incomplete string escape.");
    const char e = body[++i];
    switch (e) {
      case 'b':
        out += '\b';
        break;
      case 't':
        out += '\t';
        break;
      case 'n':
        out += '\n';
        break;
      case 'f':
        out += '\f';
        break;
      case 'r':
        out += '\r';
        break;
      case '"':
      case '\'':
      case '\\':
        out += e;
        break;
      case 'u':
      case 'x': {
        unsigned cp = 0;
        const int digits = e == 'u' ? 4 : 2;
        if (body.size() - i - 1 < static_cast<std::size_t>(digits))
          return Result::err("Incomplete hexadecimal escape.");
        for (int k = 0; k < digits; ++k) {
          const char h = body[++i];
          cp <<= 4;
          if (h >= '0' && h <= '9')
            cp |= static_cast<unsigned>(h - '0');
          else if (h >= 'a' && h <= 'f')
            cp |= static_cast<unsigned>(h - 'a' + 10);
          else if (h >= 'A' && h <= 'F')
            cp |= static_cast<unsigned>(h - 'A' + 10);
          else
            return Result::err("Invalid hexadecimal escape.");
        }
        if (cp < 0x80) {
          out += static_cast<char>(cp);
        } else if (cp < 0x800) {
          out += static_cast<char>(0xC0 | (cp >> 6));
          out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
          out += static_cast<char>(0xE0 | (cp >> 12));
          out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
          out += static_cast<char>(0x80 | (cp & 0x3F));
        }
        break;
      }
      default: {
        if (e < '0' || e > '7') return Result::err("Unknown string escape.");
        unsigned v = static_cast<unsigned>(e - '0');
        const int following = e <= '3' ? 2 : 1;
        for (int k = 0; k < following && i + 1 < body.size() &&
                        body[i + 1] >= '0' && body[i + 1] <= '7';
             ++k)
          v = v * 8 + static_cast<unsigned>(body[++i] - '0');
        out += static_cast<char>(v);
        break;
      }
    }
  }
  return Result::ok(std::move(out));
};

struct Ocl : cursiv::GrammarSpec {
  // ID runs past `$` and `@`, past the default word class: a keyword must
  // refuse those too, or `context$x` would misread as `context` + `$x`.
  static constexpr auto word_boundary = cr<"a-zA-Z0-9_$@">;

  struct WS : terminal<some(s)> {};
  struct ML_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};
  struct LINE_COMMENT : terminal<lit<"--"> + many(cr<R"(^\r\n)">)> {};

  static constexpr auto IdBody = cr<"a-zA-Z_$"> + many(cr<"a-zA-Z0-9_$@">);
  static constexpr auto Reserved =
      kw<"and", "body", "context", "def", "derive", "else", "endif",
         "endpackage", "false", "if", "implies", "in", "init", "inv", "invalid",
         "let", "not", "null", "or", "package", "post", "pre", "self", "static",
         "then", "true", "xor">;
  static constexpr auto identifierValue = [](std::string_view text) {
    return text.starts_with("_'")
               ? unescape(text.substr(1))
               : cursiv::ConversionResult<std::string>::ok(std::string(text));
  };
  struct ENUMERATION_LITERAL : terminal<IdBody + lit<"::"> + IdBody> {};

  static constexpr auto Digits = some(d);
  struct INT
      : terminal<as<std::int64_t>((lit<"0"> + !d) | (cr<"1-9"> + many(d)))> {};
  struct FLOAT_LITERAL
      : terminal<as<double>(Digits +
                            ((lit<"."> + Digits +
                              option(cr<"eE"> + option(cr<"+-">) + Digits)) |
                             (cr<"eE"> + option(cr<"+-">) + Digits)))> {};

  static constexpr auto EscapeSequence =
      lit<"\\"> + (cr<R"(btnfr"'\\)"> |
                   (option(option(cr<"0-3">) + cr<"0-7">) + cr<"0-7">) |
                   ((lit<"u"> + repeat<4>(cr<"0-9a-fA-F">)) |
                    (lit<"x"> + repeat<2>(cr<"0-9a-fA-F">))));
  struct STRING1_LITERAL
      : terminal<as<unescape>(
            lit<"\""> + many(EscapeSequence | cr<R"(^"\\\r\n)">) + lit<"\"">)> {
  };
  struct STRING2_LITERAL
      : terminal<as<unescape>(
            lit<"'"> + many(EscapeSequence | cr<R"(^'\\\r\n)">) + lit<"'">)> {};

  struct ID
      : terminal<as<identifierValue>(
            !Reserved +
            (IdBody | (lit<"_'"> + many(EscapeSequence | cr<R"(^'\\\r\n)">) +
                       lit<"'">)))> {};

  struct CollectionKind
      : rule<kw<"OrderedSet", "Bag", "Set", "Sequence", "Map">> {};

  struct Expression;
  struct ConditionalExpression;
  struct LetExpression;
  struct Type;
  struct IdentOptType;

  struct TupleTypePart
      : rule<assign<&ast::IdentOptType::name>(ref<ID>) + lit<":"> +
             assign<&ast::IdentOptType::type>(ref<Type>)> {};

  struct Type
      : rule<(assign<&ast::ParamType::keyword>(
                  kw<"Sequence", "Set", "Bag", "OrderedSet", "Collection",
                     "Ref">) +
              lit<"("> + append<&ast::ParamType::args>(ref<Type>) +
              lit<")">)  //
             | (assign<&ast::ParamType::keyword>(kw<"Map", "Function">) +
                lit<"("> + append<&ast::ParamType::args>(ref<Type>) + lit<","> +
                append<&ast::ParamType::args>(ref<Type>) + lit<")">)  //
             | (kw<"Tuple"> + lit<"("> +
                many(append<&ast::TupleType::parts>(ref<TupleTypePart>),
                     lit<",">) +
                lit<")">) |
             assign<&ast::NamedType::name>(ref<ID>)> {};

  struct IdentOptType
      : rule<assign<&ast::IdentOptType::name>(ref<ID>) +
             option(lit<":"> + assign<&ast::IdentOptType::type>(ref<Type>))> {};

  struct TuplePart
      : rule<assign<&ast::TuplePart::name>(ref<ID>) +
             option(lit<":"> + assign<&ast::TuplePart::type>(ref<Type>)) +
             lit<"="> + assign<&ast::TuplePart::value>(ref<Expression>)> {};
  struct TupleLiteral
      : rule<kw<"Tuple"> + lit<"{"> +
             some(append<&ast::TupleLiteral::parts>(ref<TuplePart>), lit<",">) +
             lit<"}">> {};

  // Literals and names -- the leaves a postfix chain climbs from.
  struct PrimaryFactor
      : rule<ref<ConditionalExpression> | ref<LetExpression> |
             ref<TupleLiteral> | create<ast::InvalidLit>(kw<"invalid">) |
             flag<&ast::NameRef::isSelf>(
                 assign<&ast::NameRef::name>(kw<"self">)) |
             create<ast::NullLit>(kw<"null">)                     //
             | assign<&ast::BoolLit::value>(kw<"true", "false">)  //
             | assign<&ast::IntLit::value>(ref<INT>)              //
             | assign<&ast::FloatLit::value>(ref<FLOAT_LITERAL>)  //
             | assign<&ast::StringLit::value>(ref<STRING1_LITERAL> |
                                              ref<STRING2_LITERAL>)   //
             | assign<&ast::EnumLit::text>(ref<ENUMERATION_LITERAL>)  //
             | (assign<&ast::SetLiteral::kind>(ref<CollectionKind>) + lit<"{"> +
                many(append<&ast::SetLiteral::items>(ref<Expression>),
                     lit<",">) +
                lit<"}">)  //
             | (assign<&ast::DirectCall::name>(ref<ID>) + lit<"("> +
                many(append<&ast::DirectCall::args>(ref<Expression>),
                     lit<",">) +
                lit<")">)                            //
             | assign<&ast::NameRef::name>(ref<ID>)  //
             | (lit<"("> + ref<Expression> + lit<")">)> {};

  // One postfix chain, not two separate suffix loops over the same span:
  // two derivations of `a.b` would fork the parse on every occurrence. A
  // bare call (`name(args)`) is a PrimaryFactor, not a step here, for the
  // same reason: chained onto any suffix it would again derive `.n(a)` two
  // ways.
  struct NavigationExpression
      : rule<ref<PrimaryFactor> +
             many(nest<&ast::Call::object>(
                      (lit<"."> | flag<&ast::Call::arrow>(lit<"->">)) +
                      assign<&ast::Call::name>(ref<ID>) + lit<"("> +
                      option(some(append<&ast::Call::params>(ref<IdentOptType>),
                                  lit<",">) +
                             lit<"|">) +
                      many(append<&ast::Call::args>(ref<Expression>),
                           lit<",">) +
                      lit<")">)  //
                  |
                  nest<&ast::IterateCall::object>(
                      lit<"->"> + kw<"iterate"> +
                      lit<"("> + assign<&ast::IterateCall::accumVar>(ref<ID>) +
                      option(lit<":"> + assign<&ast::IterateCall::iteratorType>(
                                            ref<Type>)) +
                      lit<";"> +
                      assign<&ast::IterateCall::accumParam>(ref<IdentOptType>) +
                      lit<"="> +
                      assign<&ast::IterateCall::init>(ref<Expression>) +
                      lit<"|"> +
                      assign<&ast::IterateCall::body>(ref<Expression>) +
                      lit<")">)  //
                  |
                  nest<&ast::MemberAccess::object>(
                      (lit<"."> | flag<&ast::MemberAccess::arrow>(lit<"->">)) +
                      assign<&ast::MemberAccess::name>(ref<ID>))  //
                  | nest<&ast::IndexExpr::object>(
                        lit<"["> +
                        assign<&ast::IndexExpr::index>(ref<Expression>) +
                        lit<"]">))> {};

  struct UnaryExpression
      : rule<(assign<&ast::UnaryExpr::op>(kw<"not"> | lit<"-"> | lit<"+"> |
                                          lit<"?"> | lit<"!">) +
              assign<&ast::UnaryExpr::operand>(ref<UnaryExpression>))  //
             | ref<NavigationExpression>> {};

  // Eight levels, tightest to loosest: multiplicative,
  // additive, relational, equality, `and`, `or`, `xor`, `implies`.
  // `<:`/`/:` sit with relational, `:` with equality.
  struct LogicalExpression
      : infix<UnaryExpression, ast::BinaryExpr,
              levels(left(lit<"*"> | lit<"/"> | kw<"mod", "div">),
                     left(lit<"+"> | lit<"-"> | lit<".."> | lit<"|->">),
                     left(lit<"<="> | lit<">="> | lit<"<"> | lit<">"> |
                          lit<"<:"> | lit<"/:">),
                     left(lit<"="> | lit<"<>"> | lit<"/="> | lit<":">),
                     left(kw<"and"> | lit<"&">), left(kw<"or">),
                     left(kw<"xor">), left(lit<"=>"> | kw<"implies">))> {};

  struct ConditionalExpression
      : rule<kw<"if"> + assign<&ast::IfExpr::cond>(ref<Expression>) +
             kw<"then"> + assign<&ast::IfExpr::thenExpr>(ref<Expression>) +
             kw<"else"> + assign<&ast::IfExpr::elseExpr>(ref<Expression>) +
             kw<"endif">> {};

  struct LetBinding
      : rule<assign<&ast::LetBinding::name>(ref<ID>) +
             option(lit<":"> + assign<&ast::LetBinding::type>(ref<Type>)) +
             lit<"="> + assign<&ast::LetBinding::value>(ref<Expression>)> {};

  struct LetExpression
      : rule<kw<"let"> +
             some(append<&ast::LetExpr::bindings>(ref<LetBinding>), lit<",">) +
             kw<"in"> + assign<&ast::LetExpr::body>(ref<Expression>)> {};

  struct Expression : rule<ref<LogicalExpression>> {};

  struct SingleInvariant
      : rule<kw<"context"> + assign<&ast::Invariant::contextName>(ref<ID>) +
             kw<"inv"> + option(assign<&ast::Invariant::name>(ref<ID>)) +
             lit<":"> + assign<&ast::Invariant::body>(ref<Expression>)> {};

  struct SingleDerivedAttribute
      : rule<kw<"context"> +
             assign<&ast::DerivedAttribute::qualifiedName>(
                 ref<ENUMERATION_LITERAL>) +
             lit<":"> + assign<&ast::DerivedAttribute::type>(ref<Type>) +
             option(lit<"init:"> +
                    assign<&ast::DerivedAttribute::init>(ref<Expression>)) +
             lit<"derive:"> +
             assign<&ast::DerivedAttribute::derive>(ref<Expression>)> {};

  struct ContextSpec
      : rule<ref<SingleInvariant> | ref<SingleDerivedAttribute>> {};

  struct Model : rule<some(append<&ast::Model::specs>(ref<ContextSpec>))> {};

  using entry = Model;
  using ignored = WS;
  using hidden = list<ML_COMMENT, LINE_COMMENT>;
};

}  // namespace ocl
