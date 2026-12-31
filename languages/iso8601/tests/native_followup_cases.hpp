#pragma once
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "iso8601/CoreServices.hpp"
#include "iso8601/ast.hpp"

namespace iso8601_native_followup {
template <class Language>
void run(const Language& language) {
  struct Case {
    std::string_view source, error;
  };
  constexpr Case cases[] = {
      {"1985-04-12T23:20", ""},
      {"19850412T2320", ""},
      {"1985-04-12T2320", "iso8601.format"},
      {"19850412T23:20", "iso8601.format"},
      {"12:30+0130", "iso8601.format"},
      {"1985-04-12/19850413", "iso8601.format"},
      {"1985-102/103", ""},
      {"1985-W15-5/W16-1", ""},
      {"1985W155/W161", ""},
      {"1985/1986", ""},
      {"1985-04/05", ""},
      {"1985-04/13", "iso8601.month"},
      {"1985T23:20", "iso8601.datetime-date"},
      {"1985-04T23:20", "iso8601.datetime-date"},
      {"1985-W15T23:20", "iso8601.datetime-date"},
      {"P0000-12-30T24:60:60", ""},
      {"P0000-13-00T00:00:00", "iso8601.duration-date"},
      {"P0000-00-31T00:00:00", "iso8601.duration-date"},
      {"P0000-00-00T25:00:00", "iso8601.duration-clock"},
      {"P0000-00-00T00:61:00", "iso8601.duration-clock"},
      {"P0000-00-00T00:00:60.5", "iso8601.duration-clock"},
      {"P0000-00-00T00:00:00Z", "iso8601.duration-zone"},
      {"P0000-W01-1", "iso8601.duration-week-date"},
      {"P0000-00-00T00:00:00", ""},
      {"P99999Y13M31DT25H61M61S", ""},
      {"R12345678901234567890/P1Y3DT4H6S", ""},
      {"PT2M", ""},
      {"P1YT", "iso8601.duration-time"},
      {"P1Y2W", "iso8601.duration-weeks"},
      {"PT1.0H15S", "iso8601.fraction"},
      {"P0000W011", "iso8601.duration-week-date"},
  };
  for (const auto& c : cases) {
    cursiv::test::expectCleanParse(*language.language.parser, c.source,
                                   c.source);

    const auto validated = cursiv::test::validationHelper(
        language.language, std::string(c.source));
    REQUIRE(validated.diagnostics.size() == (c.error.empty() ? 0u : 1u));
    CHECK(c.error.empty() || validated.diagnostics[0].code == c.error);
  }
  for (std::string_view source :
       {"1985-102/103", "1985-W15-5/W16-1", "1985-04/05", "1985/1986"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    bool endpoint = false;
    for (const auto* node : result.nodes()) {
      if (const auto* date = cursiv::ast_cast<iso8601::ast::DateValue>(node))
        endpoint |=
            (!date->year && (date->ordinalDay == "103" ||
                             (date->week == "16" && date->weekDay == "1") ||
                             (date->month == "05" && !date->day))) ||
            (date->year == "1986" && !date->month && !date->day);
    }
    CHECK(endpoint);
  }
  const auto result = language.language.parser->parse("P0000-12-30T24:60:60",
                                                      cursiv::kNoCancel);
  bool date = false, time = false;
  for (const auto* node : result.nodes()) {
    if (const auto* d = cursiv::ast_cast<iso8601::ast::DateValue>(node))
      date |= d->year == "0000" && d->month == "12" && d->day == "30";
    if (const auto* t = cursiv::ast_cast<iso8601::ast::TimeValue>(node))
      time |= t->hour == "24" && t->minute == "60" && t->second == "60";
  }

  CHECK(date && time);
}
}  // namespace iso8601_native_followup
