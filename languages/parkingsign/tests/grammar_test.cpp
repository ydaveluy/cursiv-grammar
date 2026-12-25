// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check each tree -- and read
// a handful of field values back, since a converter that silently returns the
// wrong value would still pass a structural check.

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "parkingsign/CoreServices.hpp"
#include "parkingsign/ast.hpp"

namespace {

using namespace parkingsign;

template <class T>
const T* as(const ast::Sign* sign) {
  if (sign == nullptr || sign->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(sign);
}

bool checkAmPm(const std::optional<ast::AmPm>& ampm, ast::AmPm want) {
  return ampm.has_value() && *ampm == want;
}

// Spot-checks against `example/example1.txt`, one per distinct sign kind plus
// the two permit variants: field values a structural check alone would miss.
void checkFields(const ast::Document& doc) {
  REQUIRE(doc.signs.size() == 27);

  const auto* sweep0 = as<ast::StreetSweepingSign>(doc.signs[0]);
  REQUIRE(sweep0 != nullptr);
  REQUIRE(sweep0->noParking);
  CHECK(sweep0->day == ast::Day::Mon);
  REQUIRE(sweep0->cleaning);
  CHECK(sweep0->time->from->hour == "9");
  REQUIRE(checkAmPm(sweep0->time->from->ampm, ast::AmPm::Am));
  REQUIRE(sweep0->time->to->noon);

  const auto* sweep2 = as<ast::StreetSweepingSign>(doc.signs[2]);
  REQUIRE(sweep2 != nullptr);
  REQUIRE(!sweep2->noParking);
  REQUIRE(!sweep2->cleaning);
  CHECK(sweep2->day == ast::Day::Tue);
  CHECK(sweep2->time->from->hour == "8");
  CHECK(sweep2->time->to->hour == "10");

  const auto* noPark7 = as<ast::NoParkingSign>(doc.signs[7]);
  REQUIRE(noPark7 != nullptr);
  REQUIRE(noPark7->noParking);
  REQUIRE(noPark7->anyTime);
  REQUIRE(noPark7->except);
  REQUIRE(noPark7->exceptDays == nullptr);

  const auto* stop8 = as<ast::NoStoppingSign>(doc.signs[8]);
  REQUIRE(stop8 != nullptr);
  REQUIRE(!stop8->towAway);
  REQUIRE(!stop8->valetOnly);
  REQUIRE(stop8->times.size() == 2);
  REQUIRE(stop8->except);
  REQUIRE(stop8->exceptDays != nullptr);
  REQUIRE(stop8->exceptDays->pair);
  CHECK(stop8->exceptDays->day1 == ast::Day::Sat);
  CHECK(stop8->exceptDays->day2 == ast::Day::Sun);

  const auto* stop10 = as<ast::NoStoppingSign>(doc.signs[10]);
  REQUIRE(stop10 != nullptr);
  REQUIRE(stop10->towAway);
  REQUIRE(stop10->valetOnly);
  REQUIRE(stop10->times.size() == 1);
  REQUIRE(!stop10->except);
  REQUIRE(stop10->exceptDays != nullptr);
  REQUIRE(stop10->exceptDays->nightly);

  const auto* single12 = as<ast::SingleTimeLimitSign>(doc.signs[12]);
  REQUIRE(single12 != nullptr);
  CHECK(single12->amount == "4");
  REQUIRE(!single12->minutes);
  REQUIRE(single12->except);
  REQUIRE(single12->exceptDays != nullptr);
  CHECK(single12->exceptDays->day1 == ast::Day::Sun);

  const auto* single16 = as<ast::SingleTimeLimitSign>(doc.signs[16]);
  REQUIRE(single16 != nullptr);
  CHECK(single16->amount == "15");
  REQUIRE(single16->minutes);
  REQUIRE(single16->exceptDays != nullptr);
  REQUIRE(single16->exceptDays->school);

  const auto* dbl18 = as<ast::DoubleTimeLimitSign>(doc.signs[18]);
  REQUIRE(dbl18 != nullptr);
  CHECK(dbl18->amount == "2");
  REQUIRE(dbl18->days1->range);
  CHECK(dbl18->days1->day1 == ast::Day::Mon);
  CHECK(dbl18->days1->day2 == ast::Day::Sat);
  CHECK(dbl18->days2->day1 == ast::Day::Sun);
  CHECK(dbl18->t1->hour == "8");
  CHECK(dbl18->t2->hour == "11");
  CHECK(dbl18->t3->hour == "11");
  CHECK(dbl18->t4->hour == "8");
  REQUIRE(!dbl18->exceptHolidays);

  const auto* dbl19 = as<ast::DoubleTimeLimitSign>(doc.signs[19]);
  REQUIRE(dbl19 != nullptr);
  REQUIRE(dbl19->exceptHolidays);

  const auto* permit24 = as<ast::PermitSign>(doc.signs[24]);
  REQUIRE(permit24 != nullptr);
  REQUIRE(!permit24->vehiclesWith);
  CHECK(permit24->districtNo == "78");
  REQUIRE(!permit24->exempted);

  const auto* permit25 = as<ast::PermitSign>(doc.signs[25]);
  REQUIRE(permit25 != nullptr);
  REQUIRE(permit25->vehiclesWith);
  CHECK(permit25->districtNo == "78");
  REQUIRE(permit25->exempted);

  const auto* permit26 = as<ast::PermitSign>(doc.signs[26]);
  REQUIRE(permit26 != nullptr);
  CHECK(permit26->districtNo == "34");
}

void auditFields(const cursiv::Parser& parser) {
  {
    const std::string source = "NOPARKING6PMTO8AMNIGHTLY";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* root = result.valueAs<ast::Document>();
    const auto* sign = root && root->signs.size() == 1
                           ? as<ast::NoParkingSign>(root->signs[0])
                           : nullptr;

    REQUIRE(sign);
    REQUIRE(sign->time);
    CHECK(sign->time->from->hour == "6");
    CHECK(sign->time->to->hour == "8");
    REQUIRE(sign->exceptDays);
    REQUIRE(sign->exceptDays->nightly);
    REQUIRE(!sign->exceptDays->day1);
    REQUIRE(!sign->exceptDays->day2);
    CHECK(sign->time->parent == sign);
    CHECK(sign->parent == root);
  }
  {
    const std::string source =
        "DISTRICT NO. 99999999999999999999999999999999999999999999999999 "
        "PERMITS EXEMPT";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* root = result.valueAs<ast::Document>();
    const auto* sign = root && root->signs.size() == 1
                           ? as<ast::PermitSign>(root->signs[0])
                           : nullptr;

    REQUIRE(sign);
    CHECK(sign->districtNo ==
          "99999999999999999999999999999999999999999999999999");
  }
  {
    const std::string source = "0002 HOUR PARKING 0008:0030AM TO 6PM";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* root = result.valueAs<ast::Document>();
    const auto* sign = root && root->signs.size() == 1
                           ? as<ast::SingleTimeLimitSign>(root->signs[0])
                           : nullptr;

    REQUIRE(sign);
    CHECK(sign->amount == "0002");
    REQUIRE(sign->time);
    CHECK(sign->time->from->hour == "0008");
    CHECK(sign->time->from->minute == "0030");
  }
}

void the_examples_parse() {
  std::vector<std::filesystem::path> files;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.path().extension() == ".parkingsign")
      files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<parkingsign::ParkingsignCoreServices,
                             parkingsign::ParkingsignSharedCoreServices,
                             parkingsign::install_core_module>();

  auditFields(*language.language.parser);
  for (const std::filesystem::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<ast::Document>();
    REQUIRE(root != nullptr);

    const auto& doc = *root;
    checkFields(doc);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("parkingsign_grammar_test");
}
