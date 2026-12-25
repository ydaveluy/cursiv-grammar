// The smoke test of the language: the one upstream corpus document parses
// clean and its escapes/params read back correctly; coverage.ics (ours, not
// upstream) exercises every component kind, folding, lists, periods,
// durations and a trigger, since one corpus file cannot.

#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "icalendar/CoreServices.hpp"
#include "icalendar/Parameters.hpp"
#include "icalendar/ast.hpp"
#include "native_regressions.hpp"

namespace {

namespace ast = icalendar::ast;

bool ieq(std::string_view a, std::string_view b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(a[i])) !=
        std::tolower(static_cast<unsigned char>(b[i])))
      return false;
  }
  return true;
}

const ast::Property* find_property(const std::vector<ast::Property*>& props,
                                   std::string_view name) {
  for (const ast::Property* const p : props)
    if (p != nullptr && ieq(p->name, name)) return p;
  return nullptr;
}

const ast::Component* find_component(const std::vector<ast::Component*>& comps,
                                     std::string_view name) {
  for (const ast::Component* const c : comps)
    if (c != nullptr && ieq(c->name, name)) return c;
  return nullptr;
}

void the_examples_parse() {
  {
    const auto language =
        cursiv::createLanguage<icalendar::IcalendarCoreServices,
                               icalendar::IcalendarSharedCoreServices,
                               icalendar::install_core_module>();
    const auto invalid = cursiv::test::validationHelper(
        language.language,
        "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:x\r\nBEGIN:X-A\r\nEND:X-"
        "B\r\nEND:VCALENDAR\r\n");
    REQUIRE(invalid.diagnostics.size() == 1);
    CHECK(invalid.diagnostics[0].message.find("different component") !=
          std::string::npos);
  }

  {
    const auto audit_language =
        cursiv::createLanguage<icalendar::IcalendarCoreServices,
                               icalendar::IcalendarSharedCoreServices,
                               icalendar::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//test//"
        "EN\r\nBEGIN:X-FOO\r\nEND:X-BAR\r\nEND:VCALENDAR\r\n");

    bool found = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* c = cursiv::ast_cast<icalendar::ast::Component>(node);
          c && c->name == "X-FOO")
        found = c->closeName == "X-BAR";
    }
    CHECK(found);
  }

  const auto language =
      cursiv::createLanguage<icalendar::IcalendarCoreServices,
                             icalendar::IcalendarSharedCoreServices,
                             icalendar::install_core_module>();

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/thunderbird_alarm.ics";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }

  // -- the upstream corpus: example1.ics --
  const std::string corpusPath =
      std::string(CURSIV_EXAMPLE_DIR) + "/example1.ics";
  const std::string corpusText = cursiv::test::readFile(corpusPath);
  REQUIRE(!corpusText.empty());

  const cursiv::ParseResult corpus = cursiv::test::expectCleanParse(
      *language.language.parser, corpusText, corpusPath);

  const auto* const corpusRoot = corpus.valueAs<ast::Document>();
  REQUIRE(corpusRoot != nullptr);
  const auto& corpusDoc = *corpusRoot;
  REQUIRE(corpusDoc.components.size() == 1);
  const ast::Component& cal = *corpusDoc.components[0];
  REQUIRE(cal.subcomponents.size() == 1);

  const ast::Property* prodid = find_property(cal.properties, "PRODID");
  REQUIRE(prodid != nullptr);
  CHECK(prodid->value == "-//xyz Corp//NONSGML PDA Calendar Version 1.0//EN");

  const ast::Component& event = *cal.subcomponents[0];
  REQUIRE(ieq(event.name, "VEVENT"));

  const ast::Property* summary = find_property(event.properties, "SUMMARY");
  REQUIRE(summary != nullptr);
  CHECK(summary->value == "Networld+Interop Conference");

  // DESCRIPTION folds across three physical lines; the fold bytes (CRLF plus
  // one leading WSP) must vanish from the joined value, escapes stay raw.
  const ast::Property* description =
      find_property(event.properties, "DESCRIPTION");
  REQUIRE(description != nullptr);
  const std::string_view descValue = description->value;
  CHECK(descValue.find("\r\n") == std::string_view::npos);
  CHECK(descValue.find('\n') == std::string_view::npos);
  CHECK(descValue ==
        "Networld+Interop Conference and Exhibit\\nAtlanta World Congress "
        "Center\\nAtlanta\\, Georgia");

  const ast::Property* attach = find_property(event.properties, "ATTACH");
  REQUIRE(attach != nullptr);
  REQUIRE(attach->params.size() == 3);
  bool sawEncoding = false;
  for (const ast::Param* const p : attach->params) {
    if (p != nullptr && ieq(p->name, "ENCODING")) {
      sawEncoding = true;
      CHECK(icalendar::parameter_values(p->rawValue) ==
            std::vector<std::string>{"BASE64"});
    }
  }
  REQUIRE(sawEncoding);

  // -- coverage.ics (ours): every component kind, folding, lists, periods --
  const std::string covText =
      cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/coverage.ics");
  REQUIRE(!covText.empty());

  const cursiv::ParseResult cov =
      cursiv::test::expectCleanParse(*language.language.parser, covText);

  const auto& covDoc = *static_cast<const ast::Document*>(cov.value);
  REQUIRE(covDoc.components.size() == 1);
  const ast::Component& covCal = *covDoc.components[0];
  REQUIRE(covCal.subcomponents.size() == 5);

  const ast::Component* tz = find_component(covCal.subcomponents, "VTIMEZONE");
  REQUIRE(tz != nullptr);
  REQUIRE(tz->subcomponents.size() == 2);
  REQUIRE(find_component(tz->subcomponents, "STANDARD"));
  REQUIRE(find_component(tz->subcomponents, "DAYLIGHT"));

  const ast::Component* ev = find_component(covCal.subcomponents, "VEVENT");
  REQUIRE(ev != nullptr);
  REQUIRE(ev->subcomponents.size() == 1);
  REQUIRE(ieq(ev->subcomponents[0]->name, "VALARM"));

  // The folded SUMMARY: two leading bytes on the continuation line are
  // "one WSP the fold consumes, one WSP that is real content" -- the joined
  // value keeps exactly one space at the fold point.
  const ast::Property* covSummary = find_property(ev->properties, "SUMMARY");
  REQUIRE(covSummary != nullptr);
  CHECK(covSummary->value ==
        "Long description folded across two physical lines to test line "
        "unfolding");

  const ast::Property* categories = find_property(ev->properties, "CATEGORIES");
  REQUIRE(categories != nullptr);
  CHECK(categories->value == "WORK,MEETING,IMPORTANT");

  const ast::Property* geo = find_property(ev->properties, "GEO");
  REQUIRE(geo != nullptr);
  {
    const std::string geoText(geo->value);
    const std::size_t scol = geoText.find(';');
    REQUIRE(scol != std::string::npos);
    const double lat = std::stod(geoText.substr(0, scol));
    const double lon = std::stod(geoText.substr(scol + 1));
    REQUIRE(lat >= 37.3);
    REQUIRE(lat <= 37.4);
    REQUIRE(lon <= -122.0);
    CHECK(lon >= -122.2);
  }

  const ast::Component* fb = find_component(covCal.subcomponents, "VFREEBUSY");
  REQUIRE(fb != nullptr);
  const ast::Property* freebusy = find_property(fb->properties, "FREEBUSY");
  REQUIRE(freebusy != nullptr);
  CHECK(freebusy->value ==
        "20240101T090000Z/20240101T100000Z,20240101T140000Z/PT1H");

  const ast::Component* todo = find_component(covCal.subcomponents, "VTODO");
  REQUIRE(todo != nullptr);
  const ast::Property* due = find_property(todo->properties, "DUE");
  REQUIRE(due != nullptr);
  CHECK(due->value == "20240201");
  REQUIRE(due->params.size() == 1);

  const ast::Component* jr = find_component(covCal.subcomponents, "VJOURNAL");
  REQUIRE(jr != nullptr);

  const ast::Property* attendee = find_property(ev->properties, "ATTENDEE");
  REQUIRE(attendee != nullptr);
  REQUIRE(attendee->params.size() == 3);

  // A calendar missing VERSION/PRODID, and an event missing DTSTAMP/UID, are
  // syntactically valid but not legal RFC 5545 -- the parser alone would not
  // see it, so this runs the validation pass.
  const cursiv::test::ValidationResult noVersion =
      cursiv::test::validationHelper(
          language.language,
          "BEGIN:VCALENDAR\r\nPRODID:-//t//t//EN\r\nBEGIN:VEVENT\r\n"
          "UID:x@example.com\r\nDTSTAMP:20240101T000000Z\r\n"
          "END:VEVENT\r\nEND:VCALENDAR\r\n");
  REQUIRE(!noVersion.diagnostics.empty());

  const cursiv::test::ValidationResult noUid = cursiv::test::validationHelper(
      language.language,
      "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//t//t//EN\r\n"
      "BEGIN:VEVENT\r\nDTSTAMP:20240101T000000Z\r\n"
      "END:VEVENT\r\nEND:VCALENDAR\r\n");
  REQUIRE(!noUid.diagnostics.empty());

  native_regressions(language.language);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("icalendar_grammar_test");
}
