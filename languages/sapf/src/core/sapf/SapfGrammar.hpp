// The sapf language: its grammar.
#pragma once

#include <cmath>
#include <numbers>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "sapf/ast.hpp"

// sapf's `number` glues an optional sign, mantissa, optional exponent, unit
// suffix and divisor with no gap allowed anywhere in between (`3.4e-3`,
// `7.5/4`, `4c`, `2pi/20`): one terminal makes that tightness the lexer's
// maximal munch. Its value is the number the language pushes.
inline double sapf_parse_number(std::string_view text) {
  std::size_t pos = 0;
  const std::size_t n = text.size();
  if (text.starts_with("0x")) {
    double hex = 0.0;
    for (const char c : text.substr(2))
      hex = hex * 16.0 + (c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10);
    return hex;
  }
  auto mantissa = [&]() -> double {
    bool negative = false;
    if (pos < n && (text[pos] == '-' || text[pos] == '+')) {
      negative = text[pos] == '-';
      ++pos;
    }
    double whole = 0.0;
    while (pos < n && text[pos] >= '0' && text[pos] <= '9') {
      whole = whole * 10.0 + static_cast<double>(text[pos] - '0');
      ++pos;
    }
    if (pos < n && text[pos] == '.') {
      ++pos;
      double frac = 0.0, scale = 1.0;
      while (pos < n && text[pos] >= '0' && text[pos] <= '9') {
        frac = frac * 10.0 + static_cast<double>(text[pos] - '0');
        scale *= 10.0;
        ++pos;
      }
      whole += frac / scale;
    }
    return negative ? -whole : whole;
  };
  auto scalar = [&]() -> double {
    double value = 1.0;
    if (text[pos] != 'p') {
      value = mantissa();
      if (pos < n && (text[pos] == 'e' || text[pos] == 'E')) {
        ++pos;
        value *= std::pow(10.0, mantissa());
      }
    }
    if (pos == n || text[pos] == '/') return value;
    switch (text[pos++]) {
      case 'p':
        ++pos;
        return value * std::numbers::pi;
      case 'M':
        return value * 1e6;
      case 'k':
        return value * 1e3;
      case 'h':
        return value * 1e2;
      case 'c':
        return value * 1e-2;
      case 'm':
        return value * 1e-3;
      default:
        return value * 1e-6;
    }
  };
  const double value = scalar();
  if (pos == n) return value;
  ++pos;
  return value / scalar();
}

inline constexpr auto sapf_word_prefix_of =
    [](std::string_view t) -> sapf::ast::WordPrefix {
  switch (t.front()) {
    case '`':
      return sapf::ast::WordPrefix::backtick;
    case '\'':
      return sapf::ast::WordPrefix::quote;
    case ',':
      return sapf::ast::WordPrefix::comma;
    default:
      return sapf::ast::WordPrefix::dot;
  }
};

inline constexpr auto sapf_unquote = [](std::string_view t) {
  return t.substr(1, t.size() - 2);
};

namespace sapf {

struct Sapf : cursiv::GrammarSpec {
  // Author Parser.cpp endOfWord: '=' and apostrophes may occur inside a
  // symbol. The wider boundary also prevents '=name' being read as '='.
  static constexpr auto SymbolChar = cr<R"(^\0\s;()\[\]{}.`,:")">;
  static constexpr auto word_boundary = SymbolChar;
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct COMMENT : terminal<lit<";"> + many(cr<R"(^\r\n)">)> {};

  struct SYMBOL : terminal<some(SymbolChar)> {};
  struct STRING : terminal<as<sapf_unquote>(through(lit<"\"">, lit<"\"">))> {};

  static constexpr auto digits = some(d);
  static constexpr auto sign = cr<"+-">;
  static constexpr auto exponent = cr<"eE"> + option(sign) + many(d);
  static constexpr auto suffix = lit<"pi"> | cr<"Mkhcmu">;
  static constexpr auto pointed =
      (digits + lit<"."> + many(d)) | (lit<"."> + digits);
  static constexpr auto scalar =
      lit<"pi"> |
      (option(sign) + (digits | pointed) + option(exponent) + option(suffix));
  static constexpr auto hexDigit = cr<"0-9a-fA-F">;
  static constexpr auto hex = lit<"0x"> + many(hexDigit);
  struct NUMBER : terminal<as<sapf_parse_number>(
                      hex | (scalar + option(lit<"/"> + scalar)))> {};

  // The rest of a word, from a character other than `Not`.
  template <auto Not>
  static constexpr auto rest = !Not + SymbolChar + many(SymbolChar);
  // A number with no point nor suffix, read to its end.
  static constexpr auto integer =
      option(sign) + digits + !d +
      ((cr<"eE"> + (sign | !sign) + many(d) + !d) | !cr<"eE">);
  static constexpr auto whole = lit<"pi"> | (integer + suffix);
  // A word that starts like a number and is none: `2^`, `1ple`, `-inf`.
  static constexpr auto broken =
      (sign + option(rest<d>)) |
      (option(integer) + lit<"p"> + option(rest<lit<"i">>)) |
      (integer + rest<cr<"pMkhcmu/">>) | (whole + rest<lit<"/">>);
  static constexpr auto divided = (integer | whole) + lit<"/">;
  struct LITERAL : terminal<rest<cr<R"(#@\\'0-9+\-p)">> |
                            (hex + rest<hexDigit>) | (!lit<"0x"> + broken) |
                            (divided + option(broken | rest<cr<R"(0-9+\-p)">> |
                                              (divided + many(SymbolChar))))> {
  };
  // `takes.leaves`, the stack effect of a parameter.
  struct STACK_EFFECT : terminal<digits + lit<"."> + many(d)> {};
  // The each operators: `@`, `@@`, `@2`, `@01`.
  struct EACH : terminal<(some(lit<"@">) + !cr<"0-9@">) |
                         (lit<"@"> + (cr<"2-9"> | some(cr<"01">)) + !d)> {};

  struct WORD_PREFIX : terminal<as<sapf_word_prefix_of>(
                           lit<"`"> | lit<"'"> | lit<","> | lit<".">)> {};

  struct Item;

  struct Operator : rule<create<ast::Operator>(assign<&ast::Operator::kind>(
                        as<ast::OpKind::add>(lit<"+">) |
                        as<ast::OpKind::subtract>(lit<"-">) |
                        as<ast::OpKind::multiply>(lit<"*">) |
                        as<ast::OpKind::divide>(lit<"/">)))> {};

  struct Number : rule<assign<&ast::NumberLiteral::value>(ref<NUMBER>)> {};

  struct EachOp
      : rule<create<ast::EachOp>(assign<&ast::EachOp::marks>(ref<EACH>))> {};

  struct String : rule<assign<&ast::StringLiteral::value>(ref<STRING>)> {};

  struct Word
      : rule<create<ast::Word>((assign<&ast::Word::prefix>(ref<WORD_PREFIX>) +
                                assign<&ast::Word::name>(ref<SYMBOL>)) |
                               assign<&ast::Word::name>(ref<LITERAL>))> {};

  struct Binding
      : rule<kw<"="> +
             ((assign<&ast::Binding::kind>(
                   as<ast::BindingKind::stack>(lit<"(">)) +
               some(append<&ast::Binding::names>(ref<SYMBOL>)) + lit<")">) |
              (assign<&ast::Binding::kind>(
                   as<ast::BindingKind::list>(lit<"[">)) +
               some(append<&ast::Binding::names>(ref<SYMBOL>)) + lit<"]">) |
              append<&ast::Binding::names>(ref<SYMBOL>))> {};

  struct Group : rule<create<ast::Group>(
                     lit<"("> + many(append<&ast::Group::items>(ref<Item>)) +
                     lit<")">)> {};

  struct List
      : rule<create<ast::ListLiteral>(
            option(flag<&ast::ListLiteral::hashPrefix>(lit<"#">)) + lit<"["> +
            many(append<&ast::ListLiteral::items>(ref<Item>)) + lit<"]">)> {};

  struct Key : rule<create<ast::Key>(lit<":"> +
                                     assign<&ast::Key::name>(ref<SYMBOL>))> {};

  struct Form
      : rule<create<ast::FormLiteral>(
            lit<"{"> +
            many(append<&ast::FormLiteral::items>(ref<Key> | ref<Item>)) +
            lit<"}"> +
            option(kw<"="> + assign<&ast::FormLiteral::name>(ref<Word>)))> {};

  struct Param : rule<assign<&ast::Param::name>(ref<SYMBOL>) +
                      option(assign<&ast::Param::effect>(ref<STACK_EFFECT>))> {
  };

  struct Function
      : rule<create<ast::FunctionLiteral>(
            lit<"\\"> +
            many(append<&ast::FunctionLiteral::params>(ref<Param>)) +
            option(assign<&ast::FunctionLiteral::doc>(ref<STRING>)) +
            assign<&ast::FunctionLiteral::body>(ref<List>) +
            option(kw<"="> + assign<&ast::FunctionLiteral::name>(ref<Word>)))> {
  };

  struct Item : rule<ref<Operator> | ref<Number> | ref<String> | ref<Word> |
                     ref<Group> | ref<List> | ref<Form> | ref<Function> |
                     ref<Binding> | ref<EachOp>> {};

  struct File
      : rule<create<ast::File> + many(append<&ast::File::items>(ref<Item>))> {};

  using entry = File;
  using ignored = list<WS, COMMENT>;
};

}  // namespace sapf
