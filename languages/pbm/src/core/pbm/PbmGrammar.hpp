#pragma once
#include "cursiv/grammar/GrammarSpec.hpp"
#include "pbm/Frames.hpp"
#include "pbm/ast.hpp"
namespace pbm {
struct Pbm : cursiv::GrammarSpec {
  struct PLAIN : terminal<lit<"P1">> {};
  struct BINARY
      : terminal<lit<"P"> + scan<detail::binaryDigit<detail::End::Last>>> {};
  struct SEQUENCE
      : terminal<lit<"P"> + scan<detail::binaryDigit<detail::End::More>>> {};
  struct FRAMED : terminal<as<[](std::string_view text) {
                    return text.substr(0, 2);
                  }>(lit<"P4!">)> {};
  struct EMPTY
      : terminal<lit<"P"> + scan<detail::binaryDigit<detail::End::Empty>>> {};
  struct OTHER_MAGIC : terminal<lit<"P"> + cr<"0235-9">> {};
  struct INVALID_MAGIC : terminal<!(lit<"P"> + d) + some(byte)> {};
  struct NUMBER : terminal<some(d)> {};
  struct BAD_NUMBER : terminal<cr<R"(^0-9 \t\r\n#)"> + many(d)> {};
  struct SPACE : terminal<some(cr<R"( \t\r\n)">)> {};
  struct FRAME_SPACE : terminal<many(cr<R"( \t\r\n)">) + cr<R"(\f\v)"> +
                                many(cr<R"( \t\r\n\f\v)">)> {};
  struct COMMENT : terminal<lit<"#"> + many(cr<R"(^\r\n)">) + cr<R"(\r\n)">> {};
  static constexpr auto gap = many(ref<SPACE> | ref<COMMENT>);
  // A raster comment must precede another pixel.
  struct PIXEL_COMMENT : terminal<ref<COMMENT> + gap + &cr<"01">> {};
  struct SEPARATOR : terminal<ref<COMMENT> | byte> {};
  struct RASTER
      : terminal<scan<[](std::string_view input) { return input.size(); }>> {};
  struct BOUNDED : terminal<scan<detail::raster>> {};
  struct SIZED : terminal<as<[](std::string_view text) {
                   return text.substr(text.find(':') + 1);
                 }>(scan<detail::sizedRaster>)> {};
  struct TRAILING : terminal<!(lit<"P"> + d) + !cr<R"(01 \t\r\n\f\v)"> +
                             !ref<PIXEL_COMMENT> + some(byte)> {};
  struct BIT : terminal<as<[](std::string_view text) { return text == "1"; }>(
                   cr<"01">)> {};
  static constexpr auto number = ref<NUMBER> | ref<BAD_NUMBER>;
  static constexpr auto height =
      assign<&ast::Image::height>(number) +
      (assign<&ast::Image::separator>(ref<SEPARATOR>) | eof);
  static constexpr auto width =
      assign<&ast::Image::width>(number) +
      ((ref<SEPARATOR> + gap + (height | eof)) | eof);
  static constexpr auto header = gap + (width | eof);
  struct PlainImage : rule<assign<&ast::Image::magic>(ref<PLAIN>) + header +
                           many(ref<SPACE> | ref<PIXEL_COMMENT> |
                                append<&ast::Image::table>(ref<BIT>)) +
                           option(assign<&ast::Image::raster>(ref<FRAME_SPACE> |
                                                               ref<TRAILING>))> {};
  struct BinaryImage
      : rule<(assign<&ast::Image::magic>(ref<BINARY> | ref<OTHER_MAGIC>) +
              header + (assign<&ast::Image::raster>(ref<RASTER>) | eof)) |
             (assign<&ast::Image::magic>(ref<SEQUENCE>) + header +
              assign<&ast::Image::raster>(ref<BOUNDED>)) |
             (assign<&ast::Image::magic>(ref<FRAMED>) + header +
              assign<&ast::Image::raster>(ref<SIZED>)) |
             (assign<&ast::Image::magic>(ref<EMPTY>) + header)> {};
  struct Document
      : rule<some(append<&ast::Document::images>(ref<PlainImage> |
                                                 ref<BinaryImage>)) |
             option(assign<&ast::Document::trailing>(ref<INVALID_MAGIC>))> {};
  using entry = Document;
};
}  // namespace pbm
