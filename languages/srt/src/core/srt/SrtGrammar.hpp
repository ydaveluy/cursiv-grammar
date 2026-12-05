#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "srt/ast.hpp"

namespace srt {

struct Srt : cursiv::GrammarSpec {
  struct BOM : terminal<lit<"\xEF\xBB\xBF">> {};
  struct NEWLINE : terminal<eol> {};
  static constexpr auto space = many(cr<R"( \t\v\f)">);
  static constexpr auto integer = space + option(cr<"+-">) + some(d);
  static constexpr auto clock = integer + lit<":"> + integer + lit<":"> +
                                integer + cr<",."> + integer;
  static constexpr auto arrow = space + lit<"-->">;
  struct TIME : terminal<clock> {};
  struct ARROW : terminal<arrow> {};
  static constexpr auto rest_of_line = many(cr<R"(^\r\n)">);
  static constexpr auto timing_line = clock + arrow + clock + rest_of_line;
  static constexpr auto number_prefix =
      space + ((option(lit<"+">) + some(d)) |
                (lit<"-"> + some(lit<"0">) + !d));
  static constexpr auto number_line = number_prefix + rest_of_line;
  static constexpr auto timing_next = some(eol) + clock + arrow + clock;
  // A number line is read only where a timing line follows it.
  struct NUMBER_LINE : terminal<!timing_line + number_line + &timing_next> {};
  struct STANDALONE_NUMBER : terminal<number_prefix + &eol> {};
  static constexpr auto text_line = !timing_line + some(cr<R"(^\r\n)">);
  struct TEXT : terminal<text_line> {};
  // A text line that is not the number line of the next caption.
  static constexpr auto plain_text = !(number_line + timing_next) + text_line;
  struct MORE_TEXT : terminal<plain_text> {};
  struct FIRST_TEXT : terminal<!ref<BOM> + plain_text> {};
  struct SETTINGS : terminal<some(cr<R"(^\r\n)">)> {};

  static constexpr auto timing_start = ref<TIME> + ref<ARROW> + ref<TIME>;
  static constexpr auto start =
      timing_start | (ref<NUMBER_LINE> + some(ref<NEWLINE>) + timing_start);
  static constexpr auto first_caption_end =
      timing_start | (ref<STANDALONE_NUMBER> + some(ref<NEWLINE>) + timing_start);

  // The rest of the timing line is the settings.
  struct Subtitle
      : rule<option(assign<&ast::Subtitle::number>(ref<NUMBER_LINE>) +
                    some(ref<NEWLINE>)) +
             assign<&ast::Subtitle::start>(ref<TIME>) + ref<ARROW> +
             assign<&ast::Subtitle::end>(ref<TIME>) +
             (assign<&ast::Subtitle::settings>(ref<SETTINGS>) | &ref<NEWLINE> | eof) +
             many(ref<NEWLINE>) +
             ((!first_caption_end + append<&ast::Subtitle::lines>(ref<TEXT>) +
               many(append<&ast::Subtitle::lines>(ref<MORE_TEXT>) |
                    ref<NEWLINE>)) |
              &first_caption_end | eof)> {};

  static constexpr auto preamble_line =
      !start + (append<&ast::Document::preamble>(ref<TEXT>) | ref<NEWLINE>);
  static constexpr auto subtitles = append<&ast::Document::subtitles>(ref<Subtitle>);
  template <class FirstText>
  static constexpr auto content =
      ((!start + (append<&ast::Document::preamble>(ref<FirstText>) | ref<NEWLINE>)) +
         many(preamble_line) + ((&start + some(subtitles)) | eof)) |
      some(subtitles) | eof;
  struct Document
      : rule<create<ast::Document> +
             ((ref<BOM> + content<TEXT>) | content<FIRST_TEXT>)> {};

  using entry = Document;
};

}  // namespace srt
