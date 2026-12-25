// The grammar test of this language: every file of example/ parses clean and
// builds a Document, and a few real field values are read back to catch a
// converter that silently returns the wrong value.

#include <deque>
#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "iso8601/CoreServices.hpp"
#include "iso8601/ast.hpp"

namespace {

namespace ast = iso8601::ast;
namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const auto language =
      cursiv::createLanguage<iso8601::Iso8601CoreServices,
                             iso8601::Iso8601SharedCoreServices,
                             iso8601::install_core_module>();
  return *language.language.parser;
}

void every_example_parses_clean() {
  std::vector<fs::path> files;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.path().extension() == ".iso8601") files.push_back(entry.path());
  CHECK(!files.empty());

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult r = cursiv::test::expectCleanParse(
        engine(), text, path.filename().string());

    ast::Document* doc = r.valueAs<ast::Document>();
    CHECK(doc != nullptr);
  }
}

ast::Document* parse_document(std::string_view text) {
  static std::deque<std::string> kept;
  static std::deque<cursiv::ParseResult> results;
  kept.emplace_back(text);
  results.emplace_back(engine().parse(kept.back(), cursiv::kNoCancel));
  const cursiv::ParseResult& r = results.back();
  CHECK(r.accepted && !r.cst().recovered() && r.diagnostics.empty());
  return r.valueAs<ast::Document>();
}

void calendar_date_extended_reads_back() {
  ast::Document* doc = parse_document("1985-04-12");
  REQUIRE(doc != nullptr);
  auto* date = std::get_if<ast::DateValue*>(&doc->value);
  REQUIRE(date != nullptr && *date != nullptr);
  CHECK((*date)->year.has_value() && *(*date)->year == "1985");
  CHECK((*date)->month.has_value() && *(*date)->month == "04");
  CHECK((*date)->day.has_value() && *(*date)->day == "12");
  CHECK(!(*date)->century.has_value());
}

void datetime_with_zone_reads_back() {
  ast::Document* doc = parse_document("1985-04-12T23:20:00");
  REQUIRE(doc != nullptr);
  auto* dt = std::get_if<ast::DateTimeValue*>(&doc->value);
  REQUIRE(dt != nullptr && *dt != nullptr);
  ast::TimeValue* time = (*dt)->time;
  REQUIRE(time != nullptr);
  CHECK(time->hour == "23");
  CHECK(time->minute.has_value() && *time->minute == "20");
  CHECK(time->second.has_value() && *time->second == "00");
  CHECK(time->zone == nullptr);
}

void time_zone_offset_reads_back() {
  ast::Document* doc = parse_document("15:27:46+01:00");
  REQUIRE(doc != nullptr);
  auto* time = std::get_if<ast::TimeValue*>(&doc->value);
  REQUIRE(time != nullptr && *time != nullptr);
  CHECK((*time)->hour == "15");
  CHECK((*time)->minute.has_value() && *(*time)->minute == "27");
  CHECK((*time)->second.has_value() && *(*time)->second == "46");
  ast::TimeZoneValue* zone = (*time)->zone;
  REQUIRE(zone != nullptr);
  CHECK(!zone->negative && !zone->utc);
  CHECK(zone->hour.has_value() && *zone->hour == "01");
  CHECK(zone->minute.has_value() && *zone->minute == "00");
}

void duration_reads_back() {
  ast::Document* doc = parse_document("P2Y10M15DT10H20M30S");
  REQUIRE(doc != nullptr);
  auto* dur = std::get_if<ast::Duration*>(&doc->value);
  REQUIRE(dur != nullptr && *dur != nullptr);
  auto* interval = std::get_if<ast::Interval*>(&(*dur)->value);
  REQUIRE(interval != nullptr && *interval != nullptr);
  auto* parts = std::get_if<ast::DurationParts*>(&(*interval)->value);
  REQUIRE(parts != nullptr && *parts != nullptr);
  CHECK((*parts)->years.has_value() && *(*parts)->years == "2");
  CHECK((*parts)->months.has_value() && *(*parts)->months == "10");
  CHECK((*parts)->days.has_value() && *(*parts)->days == "15");
  CHECK((*parts)->hours.has_value() && *(*parts)->hours == "10");
  CHECK((*parts)->minutes.has_value() && *(*parts)->minutes == "20");
  CHECK((*parts)->seconds.has_value() && *(*parts)->seconds == "30");
}

// Shapes no corpus file exercises: a bare two digits is an hour (the
// reference tries `time` before `date`), a century needs its expanded (signed)
// spelling, and a duration whose final fractional unit is minutes.
void bare_hour_and_expanded_century_read_back() {
  ast::Document* plain = parse_document("19");
  CHECK(plain != nullptr);
  if (plain != nullptr) {
    auto* time = std::get_if<ast::TimeValue*>(&plain->value);
    CHECK(time != nullptr && *time != nullptr);
    if (time != nullptr && *time != nullptr) {
      CHECK((*time)->hour == "19");
      CHECK(!(*time)->minute.has_value());
    }
  }

  ast::Document* expanded = parse_document("+019");
  CHECK(expanded != nullptr);
  if (expanded != nullptr) {
    auto* date = std::get_if<ast::DateValue*>(&expanded->value);
    CHECK(date != nullptr && *date != nullptr);
    if (date != nullptr && *date != nullptr)
      CHECK((*date)->century.has_value() && *(*date)->century == "+019");
  }
}

void duration_minutes_fraction_reads_back() {
  ast::Document* doc = parse_document("PT5,5M");
  REQUIRE(doc != nullptr);
  auto* dur = std::get_if<ast::Duration*>(&doc->value);
  REQUIRE(dur != nullptr && *dur != nullptr);
  auto* interval = std::get_if<ast::Interval*>(&(*dur)->value);
  REQUIRE(interval != nullptr && *interval != nullptr);
  auto* parts = std::get_if<ast::DurationParts*>(&(*interval)->value);
  REQUIRE(parts != nullptr && *parts != nullptr);
  CHECK((*parts)->minutes.has_value() && *(*parts)->minutes == "5,5");
}

void recurring_reads_back() {
  ast::Document* doc = parse_document("R2/P1Y6M");
  REQUIRE(doc != nullptr);
  auto* rec = std::get_if<ast::Recurring*>(&doc->value);
  REQUIRE(rec != nullptr && *rec != nullptr);
  CHECK((*rec)->count.has_value() && *(*rec)->count == "2");
  CHECK((*rec)->body != nullptr);
}

void the_sample_parses() {
  {
    const auto audit_language =
        cursiv::createLanguage<iso8601::Iso8601CoreServices,
                               iso8601::Iso8601SharedCoreServices,
                               iso8601::install_core_module>();
    cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "PT0.123456789012345678901234567890123456789S");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_sample_parses();
  every_example_parses_clean();
  calendar_date_extended_reads_back();
  datetime_with_zone_reads_back();
  time_zone_offset_reads_back();
  duration_reads_back();
  bare_hour_and_expanded_century_read_back();
  duration_minutes_fraction_reads_back();
  recurring_reads_back();
  return cursiv::test::report("iso8601_grammar_test");
}
