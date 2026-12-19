#pragma once
#include "cursiv/grammar/GrammarSpec.hpp"
#include "iso8601/ast.hpp"

namespace iso8601 {
struct Iso8601 : cursiv::GrammarSpec {
  struct Newline : terminal<some(cr<"\r\n">)> {};
  struct TMark : terminal<cr<"Tt">> {};
  struct ZMark : terminal<cr<"Zz">> {};
  struct WMark : terminal<cr<"Ww">> {};
  struct PMark : terminal<cr<"Pp">> {};
  struct YMark : terminal<cr<"Yy">> {};
  struct MMark : terminal<cr<"Mm">> {};
  struct DMark : terminal<cr<"Dd">> {};
  struct HMark : terminal<cr<"Hh">> {};
  struct SMark : terminal<cr<"Ss">> {};
  struct RMark : terminal<cr<"Rr">> {};
  struct Digit : terminal<d> {};
  struct Fraction : terminal<cr<",."> + some(d)> {};
  struct Int_ : rule<some(ref<Digit>)> {};
  struct Dec : rule<some(ref<Digit>) + option(ref<Fraction>)> {};
  struct Int2 : rule<repeat<2>(ref<Digit>)> {};
  struct Int3 : rule<repeat<3>(ref<Digit>)> {};
  struct Int4 : rule<repeat<4>(ref<Digit>)> {};
  struct SInt2p : rule<cr<"+-"> + repeat<2, 3>(ref<Digit>)> {};
  struct SInt4p : rule<cr<"+-"> +
                       repeat<4, cursiv::GrammarSpec::kUnbounded>(ref<Digit>)> {
  };
  struct Dec2 : rule<repeat<2>(ref<Digit>) + option(ref<Fraction>)> {};

  static constexpr auto YearNum = ref<Int4> | ref<SInt4p>;
  static constexpr auto LocalTimeBody =
      (assign<&ast::TimeValue::hour>(ref<Int2>) +
       ((assign<&ast::TimeValue::minute>(ref<Int2>) +
         assign<&ast::TimeValue::second>(ref<Dec2>)) |
        (lit<":"> + assign<&ast::TimeValue::minute>(ref<Int2>) + lit<":"> +
         assign<&ast::TimeValue::second>(ref<Dec2>)) |
        (lit<":"> + assign<&ast::TimeValue::minute>(ref<Dec2>)) |
        assign<&ast::TimeValue::minute>(ref<Dec2>))) |
      assign<&ast::TimeValue::hour>(ref<Dec2>);
  static constexpr auto TimeZoneBody =
      ((flag<&ast::TimeZoneValue::negative>(lit<"-">) |
        lit<"+">)+assign<&ast::TimeZoneValue::hour>(ref<Int2>) +
       option(option(lit<":">) +
              assign<&ast::TimeZoneValue::minute>(ref<Int2>))) |
      flag<&ast::TimeZoneValue::utc>(ref<ZMark>);
  static constexpr auto ZonedTimeBody =
      LocalTimeBody + option(assign<&ast::TimeValue::zone>(
                          create<ast::TimeZoneValue>(TimeZoneBody)));
  struct Time : rule<create<ast::TimeValue>((ref<TMark> + ZonedTimeBody) |
                                            ZonedTimeBody)> {};

  static constexpr auto CalendarBody =
      assign<&ast::DateValue::year>(YearNum) +
      ((assign<&ast::DateValue::month>(ref<Int2>) +
        assign<&ast::DateValue::day>(ref<Int2>)) |
       (lit<"-"> + assign<&ast::DateValue::month>(ref<Int2>) + lit<"-"> +
        assign<&ast::DateValue::day>(ref<Int2>)));
  static constexpr auto OrdinalBody =
      assign<&ast::DateValue::year>(YearNum) +
      ((lit<"-"> + assign<&ast::DateValue::ordinalDay>(ref<Int3>)) |
       assign<&ast::DateValue::ordinalDay>(ref<Int3>));
  static constexpr auto WeekBody =
      assign<&ast::DateValue::year>(YearNum) +
      ((ref<WMark> + assign<&ast::DateValue::week>(ref<Int2>) +
        option(assign<&ast::DateValue::weekDay>(ref<Digit>))) |
       (lit<"-"> + ref<WMark> + assign<&ast::DateValue::week>(ref<Int2>) +
        option(lit<"-"> + assign<&ast::DateValue::weekDay>(ref<Digit>))));
  static constexpr auto YearMonthBody =
      assign<&ast::DateValue::year>(YearNum) + lit<"-"> +
      assign<&ast::DateValue::month>(ref<Int2>);
  static constexpr auto DateBody =
      CalendarBody | OrdinalBody | WeekBody | YearMonthBody |
      assign<&ast::DateValue::year>(YearNum) |
      assign<&ast::DateValue::century>(ref<SInt2p>);
  struct Date : rule<create<ast::DateValue>(DateBody)> {};
  static constexpr auto DateTimeBody =
      assign<&ast::DateTimeValue::date>(create<ast::DateValue>(DateBody)) +
      ref<TMark> +
      assign<&ast::DateTimeValue::time>(create<ast::TimeValue>(ZonedTimeBody));
  struct DateTime : rule<create<ast::DateTimeValue>(DateTimeBody)> {};

  static constexpr auto ConciseDateBody =
      (assign<&ast::DateValue::month>(ref<Int2>) + option(lit<"-">) +
       assign<&ast::DateValue::day>(ref<Int2>)) |
      assign<&ast::DateValue::day>(ref<Int2>);
  static constexpr auto EndDateBody =
      CalendarBody | OrdinalBody | WeekBody | YearMonthBody | ConciseDateBody |
      assign<&ast::DateValue::ordinalDay>(ref<Int3>) |
      (ref<WMark> + assign<&ast::DateValue::week>(ref<Int2>) +
       option(option(lit<"-">) + assign<&ast::DateValue::weekDay>(ref<Digit>)));
  static constexpr auto EndDateTimeBody =
      assign<&ast::DateTimeValue::date>(create<ast::DateValue>(EndDateBody)) +
      ref<TMark> +
      assign<&ast::DateTimeValue::time>(create<ast::TimeValue>(ZonedTimeBody));
  struct StartPoint : rule<create<ast::Point>(assign<&ast::Point::value>(
                          ref<DateTime> | ref<Date> | ref<Time>))> {};
  struct EndPoint : rule<create<ast::Point>(assign<&ast::Point::value>(
                        create<ast::DateTimeValue>(EndDateTimeBody) |
                        create<ast::DateValue>(EndDateBody) | ref<Time>))> {};

  static constexpr auto Years =
      assign<&ast::DurationParts::years>(ref<Dec>) + ref<YMark>;
  static constexpr auto Months =
      assign<&ast::DurationParts::months>(ref<Dec>) + ref<MMark>;
  static constexpr auto Weeks =
      assign<&ast::DurationParts::weeks>(ref<Dec>) + ref<WMark>;
  static constexpr auto Days =
      assign<&ast::DurationParts::days>(ref<Dec>) + ref<DMark>;
  static constexpr auto Hours =
      assign<&ast::DurationParts::hours>(ref<Dec>) + ref<HMark>;
  static constexpr auto Minutes =
      assign<&ast::DurationParts::minutes>(ref<Dec>) + ref<MMark>;
  static constexpr auto Seconds =
      assign<&ast::DurationParts::seconds>(ref<Dec>) + ref<SMark>;
  // Duration parts are optional and keep this order; each alternative starts
  // at the first part present.
  static constexpr auto DayParts = option((Weeks + option(Days)) | Days);
  static constexpr auto MonthParts =
      option((Months + DayParts) | (Weeks + option(Days)) | Days);
  static constexpr auto DateParts = (Years + MonthParts) | (Months + DayParts) |
                                    (Weeks + option(Days)) | Days;
  static constexpr auto ClockParts =
      option((Hours + option((Minutes + option(Seconds)) | Seconds)) |
             (Minutes + option(Seconds)) | Seconds);
  static constexpr auto TimeParts =
      flag<&ast::DurationParts::hasTime>(ref<TMark>) + ClockParts;
  static constexpr auto DurationPartsBody =
      option((DateParts + option(TimeParts)) | TimeParts);
  struct Interval
      : rule<ref<PMark> + assign<&ast::Interval::value>(
                              create<ast::DurationParts>(DurationPartsBody) |
                              ref<StartPoint> | ref<EndPoint>)> {};
  template <auto Body>
  static constexpr auto DatePoint = create<ast::Point>(
      assign<&ast::Point::value>(create<ast::DateValue>(Body)));
  struct DurationRange
      : rule<(assign<&ast::DurationRange::start>(
                  DatePoint<assign<&ast::DateValue::year>(YearNum)>) +
              lit<"/"> +
              assign<&ast::DurationRange::stop>(
                  DatePoint<assign<&ast::DateValue::year>(YearNum)>)) |
             (assign<&ast::DurationRange::start>(DatePoint<YearMonthBody>) +
              lit<"/"> +
              assign<&ast::DurationRange::stop>(
                  DatePoint<assign<&ast::DateValue::month>(ref<Int2>)>)) |
             (assign<&ast::DurationRange::start>(ref<StartPoint>) + lit<"/"> +
              assign<&ast::DurationRange::stop>(ref<Interval> |
                                                ref<EndPoint>)) |
             (assign<&ast::DurationRange::start>(ref<Interval>) + lit<"/"> +
              assign<&ast::DurationRange::stop>(ref<StartPoint>))> {};
  static constexpr auto DurationBody =
      assign<&ast::Duration::value>(ref<DurationRange> | ref<Interval>);
  struct Duration : rule<DurationBody> {};
  struct Recurring
      : rule<ref<RMark> + option(assign<&ast::Recurring::count>(ref<Int_>)) +
             lit<"/"> +
             assign<&ast::Recurring::body>(
                 create<ast::Duration>(DurationBody))> {};
  struct Iso : rule<create<ast::Document>(assign<&ast::Document::value>(
                        ref<DateTime> | ref<Date> | ref<Time> | ref<Duration> |
                        ref<Recurring>)) +
                    option(ref<Newline>) + eof> {};
  using entry = Iso;
};
}  // namespace iso8601
