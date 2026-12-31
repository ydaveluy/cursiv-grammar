#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "gedcom/ast.hpp"

namespace gedcom {

struct Gedcom : cursiv::GrammarSpec {
  static constexpr auto tag_character = w | lit<"-">;
  static constexpr auto pointer = lit<"@"> + some(cr<R"(^@\r\n)">) + lit<"@">;
  // A value that is one pointer and nothing else; `@#` starts a date escape.
  static constexpr auto pointer_value = lit<"@"> + cr<R"(^@#\r\n)"> +
                                        many(cr<R"(^@\r\n)">) + lit<"@"> +
                                        !cr<R"(^\r\n)">;
  static constexpr auto tag_head =
      many(lit<" ">) + option(pointer + many(lit<" ">)) + some(tag_character);
  struct LEADING : terminal<some(cr<R"( \t\v\f)">)> {};
  struct SPACE : terminal<some(lit<" ">)> {};
  struct EOL : terminal<some(cr<R"(\r\n)">)> {};
  struct LEVEL : terminal<some(d) + &tag_head> {};
  struct TAG : terminal<some(tag_character)> {};
  struct POINTER : terminal<pointer> {};
  struct POINTER_VALUE : terminal<pointer_value> {};
  struct VALUE : terminal<!pointer_value + some(cr<R"(^\r\n)">)> {};

  struct Line
      : rule<assign<&ast::Line::level>(ref<LEVEL>) + option(ref<SPACE>) +
             option(assign<&ast::Line::name>(ref<POINTER>) +
                    option(ref<SPACE>)) +
             assign<&ast::Line::tag>(ref<TAG>) +
             option(flag<&ast::Line::hasValue>(lit<" ">) +
                    option(assign<&ast::Line::value>(ref<VALUE>) |
                           assign<&ast::Line::pointer>(ref<POINTER_VALUE>))) +
             (ref<EOL> | eof)> {};

  struct Doc : rule<option(flag<&ast::Document::bom>(lit<"\xEF\xBB\xBF">)) +
                    many(ref<LEADING> | ref<EOL>) +
                    some(append<&ast::Document::lines>(ref<Line>) +
                         many(ref<LEADING> | ref<EOL>))> {};

  using entry = Doc;
};

}  // namespace gedcom
