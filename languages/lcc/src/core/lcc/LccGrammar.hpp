#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "lcc/ast.hpp"

namespace lcc {

struct Lcc : cursiv::GrammarSpec {
  struct Letter : terminal<cr<"A-Za-z">> {};
  struct Letters : terminal<some(cr<"A-Za-z">)> {};
  struct Digits : terminal<some(d)> {};
  struct Punctuation : terminal<some(cr<R"(^A-Za-z0-9. \t\r\n)">)> {};
  struct CutterLetters : terminal<repeat<1, 3>(cr<"A-Za-z">) + !cr<"A-Za-z">> {
  };
  struct Year : terminal<repeat<4>(d) + !d> {};
  static constexpr auto SP = some(s);

  struct Cutter : rule<assign<&ast::Cutter::letter>(ref<Letters>) + option(SP) +
                       assign<&ast::Cutter::digits>(ref<Digits>)> {};

  // A blank, unless Punctuation reads it longer with the text after it.
  static constexpr auto blank = cr<R"( \t\r\n)"> | (s + !ref<Punctuation>);

  // Cutters, with no tree, up to a blank or the end of the text.
  static constexpr auto cutterText =
      ref<Letters> + option(some(blank)) + ref<Digits>;
  static constexpr auto cutterChain =
      cutterText +
      many(option(some(blank)) + &ref<CutterLetters> + cutterText) +
      (blank | eof);
  static constexpr auto cuttersAhead =
      &(option(lit<".">) + option(some(blank)) + cutterChain);
  static constexpr auto moreCuttersAhead = &(&ref<CutterLetters> + cutterChain);

  static constexpr auto anotherCutter = &ref<CutterLetters> + ref<Cutter>;
  static constexpr auto cuttersGroup =
      option(lit<"."> + option(SP)) +
      append<&ast::CallNumber::cutters>(ref<Cutter>) +
      many(option(SP) + append<&ast::CallNumber::cutters>(anotherCutter));

  // An edition ends at a blank or the end of the text.
  struct Edition
      : rule<as<std::string_view>(&ref<Year> + ref<Digits> +
                                  option(ref<Letters>) + &(blank | eof))> {};
  struct Item
      : rule<as<std::string_view>(some(ref<Letters> | ref<Digits> | lit<"."> |
                                       ref<Punctuation> | s))> {};

  // An item starts past the blanks, where neither an edition nor cutters do.
  static constexpr auto item = !s + assign<&ast::CallNumber::item>(ref<Item>);
  static constexpr auto date =
      assign<&ast::CallNumber::date>(ref<Edition>) + ((SP + item) | option(SP));
  static constexpr auto dateOrItem =
      date | (!ref<Edition> + !moreCuttersAhead + item);
  static constexpr auto dateOrItemAfterNumber =
      date | (!ref<Edition> + !cuttersAhead + item);
  static constexpr auto tail = (SP + dateOrItem) | option(SP);

  // After the number: with blanks first, or without any.
  struct CallNumber
      : rule<option(SP) + assign<&ast::CallNumber::topic>(ref<Letter>) +
             option(assign<&ast::CallNumber::subtopic>(ref<Letters>)) +
             option(SP) +
             some(append<&ast::CallNumber::subclasses>(ref<Digits>), lit<".">) +
             ((SP + option((cuttersGroup + tail) | dateOrItemAfterNumber)) |
              (!s + option(cuttersGroup + tail)))> {};

  using entry = CallNumber;
};

}  // namespace lcc
