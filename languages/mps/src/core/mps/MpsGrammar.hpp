#pragma once

#include <unordered_set>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "cursiv/utils/CaseFold.hpp"
#include "mps/ast.hpp"

namespace mps {

template <std::size_t Pad>
inline constexpr auto fieldText = [](std::string_view text) {
  text.remove_prefix(Pad);
  const auto first = text.find_first_not_of(" \t");
  return first == text.npos
             ? text.substr(text.size())
             : text.substr(first, text.find_last_not_of(" \t") - first + 1);
};

// An aligned free card can spell a different row or column in fixed format.
inline std::size_t fixedReferences(std::string_view input) {
  enum class Section { Other, Rows, Columns, Data, Bounds };
  Section section = Section::Other;
  std::unordered_set<std::string_view> rows, columns;
  const auto field = [](std::string_view line, std::size_t offset) {
    return offset < line.size() ? fieldText<0>(line.substr(offset, 8))
                                : std::string_view{};
  };
  while (!input.empty()) {
    const auto end = input.find_first_of("\r\n");
    const auto line = input.substr(0, end);
    input.remove_prefix(end == input.npos ? input.size() : end + 1);
    if (line.empty() || line.front() == '*') continue;
    if (line.front() != ' ') {
      const auto header = line.substr(0, line.find_first_of(" \t"));
      const auto is = [header](std::string_view key) {
        return cursiv::foldedEqual(header, key);
      };
      if (is("NAME")) {
        const auto name = line.find_first_not_of(' ', 4);
        if (name != line.npos && name < 14) return 0;
      }
      if (is("ROWS"))
        section = Section::Rows;
      else if (is("COLUMNS"))
        section = Section::Columns;
      else if (is("RHS") || is("RANGES"))
        section = Section::Data;
      else if (is("BOUNDS"))
        section = Section::Bounds;
      else
        section = Section::Other;
    } else if (section == Section::Rows) {
      if (auto row = field(line, 4); !row.empty()) rows.insert(row);
    } else if (section == Section::Columns || section == Section::Data) {
      const auto row = field(line, 14), other = field(line, 39);
      if (section == Section::Columns) {
        if (row == "'MARKER'") continue;
        if (auto column = field(line, 4); !column.empty())
          columns.insert(column);
      }
      if ((!row.empty() && !rows.contains(row)) ||
          (!other.empty() && !rows.contains(other)))
        return 0;
    } else if (section == Section::Bounds) {
      if (auto column = field(line, 14);
          !column.empty() && !columns.contains(column))
        return 0;
    }
  }
  return 1;
}

template <bool Fixed>
constexpr auto cardFormat(auto fixed, auto free) {
  if constexpr (Fixed)
    return fixed;
  else
    return free;
}

struct Mps : cursiv::GrammarSpec {
  static constexpr auto word_boundary = cr<R"(^ \t\r\n\f\v)">;
  static constexpr auto space = some(cr<R"( \t\f\v)">);
  struct EOL : terminal<eol> {};
  struct BlankLine : terminal<(option(space) + eol) | (space + eof)> {};
  struct COMMENT : terminal<lit<"*"> + many(cr<R"(^\r\n)">)> {};
  static constexpr auto wordText = some(cr<R"(^ \t\r\n\f\v)">);
  struct WORD : terminal<wordText> {};
  // The rest of the NAME card after the name, such as `SIZE: N=97, M=57`.
  struct NameRemark
      : terminal<!ikw<"FREE"> + wordText + many(space + wordText)> {};
  struct MarkerKind : terminal<as<[](std::string_view text) {
    return text.substr(1, text.size() - 2);
  }>(lit<"'"> + many(cr<R"(^'\r\n)">) + lit<"'">)> {};
  template <cursiv::str Text>
  struct Header : terminal<as<[](std::string_view text) {
    const auto first = text.find_first_not_of(" \t\f\v");
    return text.substr(first, text.find_last_not_of(" \t\f\v") - first + 1);
  }>(option(space) + ikw<Text> + option(space) + &(cr<R"(\r\n)"> | eof))> {};
  static constexpr auto gaps =
      many(ref<BlankLine> | (ref<COMMENT> + (ref<EOL> | eof)));
  static constexpr auto cell = cr<R"(^\t\f\v\r\n)">;
  static constexpr auto numberChar = cr<R"(0-9+.,DEdeINFNAnafin\x2d)">;
  static constexpr auto lineEnd = &(cr<R"(\r\n)"> | eof);
  static constexpr auto cardEnd = option(space) + lineEnd;
  static constexpr auto sign = option(cr<"+-">);
  static constexpr auto decimal =
      (some(d) + option(lit<"."> + many(d))) | (lit<"."> + some(d));
  static constexpr auto number =
      sign +
      ((decimal + option(cr<"DdEe"> + sign + some(d))) | ikw<"inf", "nan">);
  template <std::size_t Min>
  static constexpr auto numberField = &(repeat<0, 11>(lit<" ">) + number) +
                                      repeat<Min, 12>(lit<" "> | numberChar);
  static constexpr auto lastNumber =
      &(many(lit<" ">) + number + cardEnd) + numberField<1>;
  template <std::size_t Pad, std::size_t Width>
  struct Field : terminal<as<fieldText<Pad>>(repeat<Pad>(lit<" ">) +
                                             repeat<Width>(cell))> {};
  template <std::size_t Pad, std::size_t Width>
  struct LastField : terminal<as<fieldText<Pad>>(repeat<Pad>(lit<" ">) +
                                                 repeat<1, Width>(cell))> {};
  template <std::size_t Pad, std::size_t Width, auto Shape>
  struct StartField
      : terminal<as<fieldText<Pad>>(&Shape + repeat<Pad>(lit<" ">) +
                                    repeat<Width>(cell))> {};
  static constexpr auto nameField = repeat<8>(cell) + lit<"  ">;
  static constexpr auto hasName = &(repeat<0, 7>(lit<" ">) + word_boundary);
  static constexpr auto fixedCardBody =
      lit<"    "> + nameField + hasName + nameField +
      option(numberField<12> + lit<"   "> + hasName + nameField) + lastNumber +
      cardEnd;
  static constexpr auto fixedRowBody = lit<" "> + cr<"ELGN"> + lit<"  "> +
                                       repeat<1, 8>(cell) + option(space) +
                                       lineEnd;
  static constexpr auto fixedMarkerBody =
      lit<"    "> + repeat<8>(cell) + lit<"  'MARKER'"> + space +
      ref<MarkerKind> + option(space) + lineEnd;
  static constexpr auto boundSet = lit<" "> + nameField + hasName;
  static constexpr auto fixedBoundBody =
      lit<" "> +
      (((lit<"UP"> | lit<"LO"> | lit<"FX"> | lit<"LI"> | lit<"UI"> | lit<"SC"> |
         lit<"SI">)+boundSet +
        nameField + lastNumber) |
       ((lit<"FR"> | lit<"BV"> | lit<"MI"> | lit<"PL">)+boundSet +
        repeat<1, 8>(cell))) +
      cardEnd;
  static constexpr auto end = option(space) + (ref<EOL> | eof) + gaps;
  static constexpr auto boundary =
      (option(space) +
       ikw<"NAME", "OBJSENSE", "QSECTION", "QCMATRIX", "CSECTION">) |
      ref<Header<"ROWS">> | ref<Header<"COLUMNS">> | ref<Header<"RHS">> |
      ref<Header<"RANGES">> | ref<Header<"BOUNDS">> | ref<Header<"QUADOBJ">> |
      ref<Header<"QMATRIX">> | ref<Header<"ENDATA">> | ref<Header<"SOS">> |
      ref<Header<"SETS">>;
  template <auto Name>
  struct Entry : rule<assign<Name>(ref<WORD>) +
                      option(space + assign<&ast::Entry::value>(ref<WORD>))> {};
  template <bool Fixed>
  struct RowDecl
      : rule<cardFormat<Fixed>(
            assign<&ast::RowDecl::type>(ref<StartField<1, 1, fixedRowBody>>) +
                assign<&ast::RowDecl::name>(ref<LastField<2, 8>>),
            !boundary + option(space) + assign<&ast::RowDecl::type>(ref<WORD>) +
                space + assign<&ast::RowDecl::name>(ref<WORD>))> {};
  template <std::size_t Pad, auto Name>
  struct FixedEntry : rule<assign<Name>(ref<Field<Pad, 8>>) +
                           assign<&ast::Entry::value>(ref<LastField<2, 12>>)> {
  };
  // `Name` is the member that holds the first name of each entry.
  template <bool Fixed, auto Name>
  struct ColumnCard
      : rule<cardFormat<Fixed>(
            assign<&ast::ColumnCard::name>(
                ref<StartField<4, 8, fixedCardBody>>) +
                append<&ast::ColumnCard::entries>(ref<FixedEntry<2, Name>>) +
                option(append<&ast::ColumnCard::entries>(
                    ref<FixedEntry<3, Name>>)),
            !boundary + option(space) +
                assign<&ast::ColumnCard::name>(ref<WORD>) +
                some(space +
                     append<&ast::ColumnCard::entries>(ref<Entry<Name>>)))> {};
  template <bool Fixed>
  struct Marker
      : rule<cardFormat<Fixed>(
            assign<&ast::Marker::name>(ref<StartField<4, 8, fixedMarkerBody>>) +
                lit<"  'MARKER'"> + space +
                assign<&ast::Marker::kind>(ref<MarkerKind>),
            !boundary + option(space) + assign<&ast::Marker::name>(ref<WORD>) +
                space + lit<"'MARKER'"> + space +
                assign<&ast::Marker::kind>(ref<MarkerKind>))> {};
  template <std::size_t Pad>
  static constexpr auto fixedDataEntry =
      append<&ast::DataCard::fields>(ref<Field<Pad, 8>>) +
      append<&ast::DataCard::fields>(ref<LastField<2, 12>>);
  template <bool Fixed>
  struct DataCard
      : rule<cardFormat<Fixed>(
            append<&ast::DataCard::fields>(
                ref<StartField<4, 8, fixedCardBody>>) +
                fixedDataEntry<2> + option(fixedDataEntry<3>),
            !boundary + some(append<&ast::DataCard::fields>(ref<WORD>), space,
                             leading))> {};
  template <bool Fixed>
  struct BoundCard
      : rule<cardFormat<Fixed>(
            assign<&ast::BoundCard::key>(
                ref<StartField<1, 2, fixedBoundBody>>) +
                append<&ast::BoundCard::fields>(ref<Field<1, 8>>) +
                append<&ast::BoundCard::fields>(ref<LastField<2, 8>>) +
                option(append<&ast::BoundCard::fields>(ref<LastField<2, 12>>)),
            !boundary + option(space) +
                assign<&ast::BoundCard::key>(ref<WORD>) +
                many(space + append<&ast::BoundCard::fields>(ref<WORD>)))> {};
  template <bool Fixed>
  struct Quadratic
      : rule<(assign<&ast::QuadraticSection::kind>(ref<Header<"QUADOBJ">> |
                                                   ref<Header<"QMATRIX">>) |
              (option(space) +
               assign<&ast::QuadraticSection::kind>(
                   ikw<"QSECTION", "QCMATRIX">) +
               space + assign<&ast::QuadraticSection::row>(ref<WORD>))) +
             end +
             many(append<&ast::QuadraticSection::cards>(
                      ref<ColumnCard<Fixed, &ast::ColumnEntry::column>>) +
                  end)> {};
  static constexpr auto sense = ikw<"MAX", "MIN">;
  static constexpr auto objectiveSense =
      append<&ast::Model::objectiveSenses>(sense);
  static constexpr auto nameRemark =
      option(space + assign<&ast::Model::remark>(ref<NameRemark>));
  template <bool Fixed>
  static constexpr auto cards =
      option(option(space) + ikw<"NAME"> +
             option(space + assign<&ast::Model::name>(ref<WORD>) +
                    cardFormat<Fixed>(
                        nameRemark,
                        option(space + flag<&ast::Model::free>(ikw<"FREE">)) +
                            nameRemark)) +
             end) +
      many((option(space) + ikw<"OBJSENSE"> + option(space + objectiveSense) +
            end + many(option(space) + objectiveSense + end)) |
           (ref<Header<"ROWS">> + end +
            many(append<&ast::Model::rows>(ref<RowDecl<Fixed>>) + end)) |
           (ref<Header<"COLUMNS">> + end +
            many(append<&ast::Model::columns>(
                     ref<Marker<Fixed>> |
                     ref<ColumnCard<Fixed, &ast::RowEntry::row>>) +
                 end)) |
           (ref<Header<"RHS">> + end +
            many(append<&ast::Model::rhs>(ref<DataCard<Fixed>>) + end)) |
           (ref<Header<"RANGES">> + end +
            many(append<&ast::Model::ranges>(ref<DataCard<Fixed>>) + end)) |
           (ref<Header<"BOUNDS">> + end +
            many(append<&ast::Model::bounds>(ref<BoundCard<Fixed>>) + end)) |
           append<&ast::Model::quadratic>(ref<Quadratic<Fixed>>));
  template <bool Fixed>
  struct Deck : rule<cards<Fixed> + ref<Header<"ENDATA">> + option(end)> {};
  template <auto Body>
  struct Line : terminal<Body> {};
  template <auto Head, auto Card>
  static constexpr auto fixedSection = Head + end + many(Card + end);
  // A deck whose cards all keep to the columns of the fixed format, a line at a
  // time.
  struct FixedDeck
      : rule<
            option(option(space) + ikw<"NAME"> +
                   option(space + ref<WORD> + option(space + ref<NameRemark>)) +
                   end) +
            many(fixedSection<option(space) + ikw<"OBJSENSE"> +
                                  option(space + sense),
                              option(space) + sense> |
                 fixedSection<ref<Header<"ROWS">>, ref<Line<fixedRowBody>>> |
                 fixedSection<ref<Header<"COLUMNS">>,
                              ref<Line<fixedMarkerBody | fixedCardBody>>> |
                 fixedSection<ref<Header<"RHS">> | ref<Header<"RANGES">> |
                                  ref<Header<"QUADOBJ">> |
                                  ref<Header<"QMATRIX">> |
                                  (option(space) + ikw<"QSECTION", "QCMATRIX"> +
                                   space + ref<WORD>),
                              ref<Line<fixedCardBody>>> |
                 fixedSection<ref<Header<"BOUNDS">>,
                              ref<Line<fixedBoundBody>>>) +
            ref<Header<"ENDATA">>> {};
  struct FixedReferences : terminal<&scan<fixedReferences> + boundary> {};
  static constexpr auto fixed = &ref<FixedReferences> + ref<FixedDeck>;
  struct Model : rule<gaps + ((&ref<FixedReferences> + ref<Deck<true>>) |
                              (!fixed + ref<Deck<false>>))> {};
  using entry = Model;
};

}  // namespace mps
