#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "stacktrace/ast.hpp"

namespace stacktrace {

struct Stacktrace : cursiv::GrammarSpec {
  static constexpr auto horizontal = some(cr<R"( \t\f)">);
  static constexpr auto javaWord = some(cr<R"(^.()/:@ \t\r\n\f)">);
  static constexpr auto threadLabel =
      lit<R"(Exception in thread ")"> + many(cr<R"(^"\r\n)">) + lit<"\"">;
  static constexpr auto caption = lit<"Caused by:"> | lit<"Suppressed:">;
  static constexpr auto namePart = javaWord + lit<".">;
  static constexpr auto originPart = some(cr<R"(^/()\r\n)">) + lit<"/">;
  static constexpr auto fileName = some(cr<R"(^():\r\n)">);
  static constexpr auto circularStart = lit<"[CIRCULAR REFERENCE: ">;
  static constexpr auto lineEnd = &(eol | eof);
  static constexpr auto exceptionHead = option(threadLabel + horizontal) +
                                        many(namePart) + javaWord +
                                        &(lit<":"> | eol | eof);
  static constexpr auto frameLine =
      lit<"at"> + horizontal +
      option(originPart + option(originPart | lit<"/">)) + some(namePart) +
      option(javaWord) + lit<"("> + fileName + option(lit<":"> + some(d)) +
      lit<")"> + lineEnd;
  static constexpr auto ellipsisLine =
      lit<"..."> + horizontal + some(d) + horizontal + lit<"more"> + lineEnd;
  static constexpr auto nextLine =
      exceptionHead |
      (option(horizontal) +
       (frameLine | ellipsisLine |
        (caption + horizontal + (circularStart | exceptionHead))));
  struct HSP : terminal<horizontal> {};
  struct EOL : terminal<eol> {};
  struct JAVA_WORD : terminal<javaWord> {};
  struct NUMBER : terminal<some(d)> {};
  // A named Java class loader may contain horizontal whitespace.
  struct OriginPart : terminal<originPart> {};
  struct Origin : rule<as<std::string_view>(
                      ref<OriginPart> + option(ref<OriginPart> | lit<"/">))> {};
  struct FileName : terminal<fileName> {};
  struct Message : terminal<as<[](std::string_view text) {
    text.remove_prefix(1);
    if (text.starts_with(' ')) text.remove_prefix(1);
    return text;
  }>(lit<":"> + many(cr<R"(^\r\n)">) +
                   many(eol + !nextLine + !eof + many(cr<R"(^\r\n)">)))> {};
  struct Thread : terminal<as<[](std::string_view text) {
    return text.substr(21, text.size() - 22);
  }>(threadLabel)> {};
  struct Circular : terminal<as<[](std::string_view text) {
    text.remove_prefix(21);
    if (text.ends_with(']')) text.remove_suffix(1);
    return text;
  }>(circularStart + many(cr<R"(^\r\n)">))> {};
  struct Caption : terminal<caption> {};
  struct QualifiedClass : rule<some(ref<JAVA_WORD>, lit<".">)> {};
  struct MessageLine
      : rule<option(assign<&ast::MessageLine::thread>(ref<Thread>) + ref<HSP>) +
             assign<&ast::MessageLine::className>(ref<QualifiedClass>) +
             option(assign<&ast::MessageLine::message>(ref<Message>))> {};
  struct AtLine
      : rule<option(assign<&ast::AtLine::indentation>(ref<HSP>)) + lit<"at"> +
             ref<HSP> + option(assign<&ast::AtLine::origin>(ref<Origin>)) +
             assign<&ast::AtLine::className>(ref<QualifiedClass>) + lit<"."> +
             option(assign<&ast::AtLine::method>(ref<JAVA_WORD>)) + lit<"("> +
             assign<&ast::AtLine::file>(ref<FileName>) +
             option(lit<":"> + assign<&ast::AtLine::line>(ref<NUMBER>)) +
             lit<")">> {};
  struct EllipsisLine
      : rule<option(assign<&ast::EllipsisLine::indentation>(ref<HSP>)) +
             lit<"..."> + ref<HSP> +
             assign<&ast::EllipsisLine::more>(ref<NUMBER>) + ref<HSP> +
             lit<"more">> {};
  static constexpr auto end = ref<EOL> | eof;
  struct Section
      : rule<option(assign<&ast::Section::indentation>(ref<HSP>)) +
             assign<&ast::Section::caption>(ref<Caption>) + ref<HSP> +
             (assign<&ast::Section::circularReference>(ref<Circular>) |
              assign<&ast::Section::message>(ref<MessageLine>)) +
             end +
             many(append<&ast::Section::frames>(ref<AtLine> |
                                                ref<EllipsisLine>) +
                  end)> {};
  struct StackTrace
      : rule<some(append<&ast::StackTrace::messages>(ref<MessageLine>) + end) +
             many(append<&ast::StackTrace::frames>(ref<AtLine> |
                                                   ref<EllipsisLine>) +
                  end) +
             many(append<&ast::StackTrace::sections>(ref<Section>))> {};
  using entry = StackTrace;
};

}  // namespace stacktrace
