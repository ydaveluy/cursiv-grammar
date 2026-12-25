#pragma once

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "jam/ast.hpp"
namespace jam_native_followup {
template <class Language>
void run(const Language& language) {
  namespace a = jam::ast;
  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser,
      "# intro\n[3/4] F#dim/G# Esus4/Db G+ | C C7 | %%\n# middle\n| Dm7-5");
  const auto* root = result.template valueAs<a::Jam>();

  REQUIRE(root);
  REQUIRE(root->sections.size() == 1);
  REQUIRE(root->sections[0]->measures.size() == 4);
  const auto& measures = root->sections[0]->measures;
  REQUIRE(measures[0]->meter);
  CHECK(measures[0]->meter->numerator == 3);
  CHECK(measures[0]->meter->denominator == 4);
  REQUIRE(measures[0]->items.size() == 3);
  REQUIRE(measures[2]->items.size() == 1);
  REQUIRE(measures[3]->items.size() == 1);
  const auto* sharp = cursiv::ast_cast<a::Chord>(measures[0]->items[0]);
  const auto* sus = cursiv::ast_cast<a::Chord>(measures[0]->items[1]);
  const auto* aug = cursiv::ast_cast<a::Chord>(measures[0]->items[2]);
  const auto* repeat =
      cursiv::ast_cast<a::RepeatMeasure>(measures[2]->items[0]);
  const auto* altered = cursiv::ast_cast<a::Chord>(measures[3]->items[0]);
  REQUIRE(sharp);
  REQUIRE(sharp->note);
  CHECK(sharp->note->key == "F");
  CHECK(sharp->note->accidental == a::Accidental::sharp);
  CHECK(sharp->quality == a::Quality::dim);
  REQUIRE(sharp->bass);
  CHECK(sharp->bass->key == "G");
  CHECK(sharp->bass->accidental == a::Accidental::sharp);
  REQUIRE(sus);
  CHECK(sus->quality == a::Quality::sus);
  CHECK(sus->extension == 4);
  REQUIRE(sus->bass);
  CHECK(sus->bass->key == "D");
  CHECK(sus->bass->accidental == a::Accidental::flat);
  REQUIRE(aug);
  CHECK(aug->quality == a::Quality::aug_plus);
  REQUIRE(repeat);
  REQUIRE(repeat->count == 2);
  CHECK(repeat->parent == measures[2]);
  REQUIRE(altered);
  CHECK(altered->quality == a::Quality::m);
  CHECK(altered->extension == 7);
  CHECK(altered->alterationSign == a::Sign::minus);
  CHECK(altered->alteration == 5);
  const auto beats =
      cursiv::test::expectCleanParse(*language.language.parser, "C / G");
  const auto* beatRoot = beats.template valueAs<a::Jam>();

  REQUIRE(beatRoot);
  REQUIRE(beatRoot->sections.size() == 1);
  REQUIRE(beatRoot->sections[0]->measures.size() == 1);
  REQUIRE(beatRoot->sections[0]->measures[0]->items.size() == 3);
  REQUIRE(cursiv::ast_cast<a::RepeatChord>(
      beatRoot->sections[0]->measures[0]->items[1]));
  cursiv::test::expectCleanParse(*language.language.parser, "#\nF#\n# end");

  for (const auto* source : {"[0/4] C", "[4/257] C"}) {
    const auto checked =
        cursiv::test::validationHelper(language.language, source);
    REQUIRE(checked.diagnostics.size() == 1);
    CHECK(checked.diagnostics[0].code == "jam.meter");
  }
}
}  // namespace jam_native_followup
