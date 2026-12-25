

#include "converter_cases.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "extended_class_cases.hpp"
#include "modern_cases.hpp"
#include "pcre/CoreServices.hpp"
#include "pcre/ast.hpp"
#include "x_mode_tests.hpp"
// The grammar lane: every document under example/ and tests/ parses clean
// (no repair, no diagnostic), and one pattern is read back field by field --
// a structural check alone would miss a converter that silently returns the
// wrong value.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

template <class T>
const T* nodeAs(const pcre::ast::Node* n) {
  if (n == nullptr || n->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(n);
}

// a(?<year>\d{4})b*|c -- a name capture around a range-quantified class
// shorthand, a star-quantified literal, and a second, one-item branch.
void checkReadback(const cursiv::Parser& parser) {
  const std::string text = "a(?<year>\\d{4})b*|c";
  const auto result = cursiv::test::expectCleanParse(parser, text, text);
  const auto* const doc = result.valueAs<pcre::ast::Pcre>();
  REQUIRE(doc != nullptr);
  REQUIRE(doc->pattern != nullptr);

  const pcre::ast::Alternation& alt = *doc->pattern;
  REQUIRE(alt.branches.size() == 2);

  const pcre::ast::Sequence& branch1 = *alt.branches[0];
  REQUIRE(branch1.items.size() == 3);

  const auto* const a = nodeAs<pcre::ast::Literal>(branch1.items[0]);
  REQUIRE(a != nullptr);
  CHECK(a->text == "a");

  const auto* const group = nodeAs<pcre::ast::Group>(branch1.items[1]);
  REQUIRE(group != nullptr);
  CHECK(group->kind == pcre::ast::GroupKind::named_angle);
  CHECK(group->name == "year");
  REQUIRE(group->body != nullptr);
  REQUIRE(group->body->branches.size() == 1);
  const pcre::ast::Sequence& groupBody = *group->body->branches[0];
  REQUIRE(groupBody.items.size() == 1);

  const auto* const quantifiedClass =
      nodeAs<pcre::ast::Quantified>(groupBody.items[0]);
  REQUIRE(quantifiedClass != nullptr);
  CHECK(quantifiedClass->kind == pcre::ast::QuantifierKind::range);
  CHECK(quantifiedClass->from == 4);
  REQUIRE(!quantifiedClass->hasComma);
  const auto* const charType =
      nodeAs<pcre::ast::CharacterType>(quantifiedClass->operand);
  REQUIRE(charType != nullptr);
  CHECK(charType->text == "\\d");

  const auto* const bStar = nodeAs<pcre::ast::Quantified>(branch1.items[2]);
  REQUIRE(bStar != nullptr);
  CHECK(bStar->kind == pcre::ast::QuantifierKind::star);
  const auto* const b = nodeAs<pcre::ast::Literal>(bStar->operand);
  REQUIRE(b != nullptr);
  CHECK(b->text == "b");

  const pcre::ast::Sequence& branch2 = *alt.branches[1];
  REQUIRE(branch2.items.size() == 1);
  const auto* const c = nodeAs<pcre::ast::Literal>(branch2.items[0]);
  REQUIRE(c != nullptr);
  CHECK(c->text == "c");
}

// [.][^]a] -- inside a class `.` is a plain byte, and a `]` first in it is a
// member, after the `^` that negates it.
void checkClasses(const cursiv::Parser& parser) {
  const std::string text = "[.][^]a]";
  const auto result = cursiv::test::expectCleanParse(parser, text, text);
  const auto* const doc = result.valueAs<pcre::ast::Pcre>();
  REQUIRE(doc != nullptr);
  REQUIRE(doc->pattern != nullptr);
  REQUIRE(doc->pattern->branches.size() == 1);
  const pcre::ast::Sequence& items = *doc->pattern->branches[0];
  REQUIRE(items.items.size() == 2);

  const auto* const dot = nodeAs<pcre::ast::CharacterClass>(items.items[0]);
  REQUIRE(dot != nullptr);
  REQUIRE(!dot->negate);
  REQUIRE(dot->atoms.size() == 1);
  const auto* const dotLit = nodeAs<pcre::ast::Literal>(dot->atoms[0]);
  REQUIRE(dotLit != nullptr);
  CHECK(dotLit->text == ".");

  const auto* const neg = nodeAs<pcre::ast::CharacterClass>(items.items[1]);
  REQUIRE(neg != nullptr);
  REQUIRE(neg->negate);
  REQUIRE(neg->atoms.size() == 2);
  const auto* const bracket = nodeAs<pcre::ast::Literal>(neg->atoms[0]);
  const auto* const a = nodeAs<pcre::ast::Literal>(neg->atoms[1]);
  REQUIRE(bracket != nullptr);
  CHECK(bracket->text == "]");
  REQUIRE(a != nullptr);
  CHECK(a->text == "a");
}

// [01[:alpha:]%] -- pcre2pattern's own example: `[:alpha:]` inside a class is
// a POSIX class among the literals, not a `[` that the next `]` closes.
void checkPosixClass(const cursiv::Parser& parser) {
  const std::string text = "[01[:alpha:]%]";
  const auto result = cursiv::test::expectCleanParse(parser, text, text);
  const auto* const doc = result.valueAs<pcre::ast::Pcre>();
  REQUIRE(doc != nullptr);
  REQUIRE(doc->pattern != nullptr);
  REQUIRE(doc->pattern->branches.size() == 1);
  REQUIRE(doc->pattern->branches[0]->items.size() == 1);
  const auto* const cls =
      nodeAs<pcre::ast::CharacterClass>(doc->pattern->branches[0]->items[0]);
  REQUIRE(cls != nullptr);
  REQUIRE(cls->atoms.size() == 4);
  const auto* const posix =
      nodeAs<pcre::ast::PosixCharacterClass>(cls->atoms[2]);
  REQUIRE(posix != nullptr);
  REQUIRE(!posix->negate);
  CHECK(posix->name == "alpha");
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<pcre::PcreCoreServices,
                                               pcre::PcreSharedCoreServices,
                                               pcre::install_core_module>();
  cursiv::test::expectCleanParse(*language.language.parser, "()");
  cursiv::test::expectCleanParse(*language.language.parser, "|a");
  cursiv::test::expectCleanParse(*language.language.parser, "(?:)");
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<pcre::PcreCoreServices,
                                               pcre::PcreSharedCoreServices,
                                               pcre::install_core_module>();
  pcre_converter_cases::run(*language.language.parser);
  pcre_x_modes::run(language);
  pcre_audit::modern_cases(language);
  pcre_audit::extended_class_cases(language);
  const cursiv::Parser& parser = *language.language.parser;

  std::vector<std::string> examples;
  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.is_regular_file() && entry.path().extension() == ".pcre")
      examples.push_back(entry.path().string());
  REQUIRE(!examples.empty());

  for (const std::string& path : examples) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const auto result = cursiv::test::expectCleanParse(parser, text, path);
    CHECK(result.valueAs<pcre::ast::Pcre>() != nullptr);
  }

  // newline_conventions.pcre: the four (*...) newline conventions the
  // corpus under example/ never spells (only (*CR) does).
  {
    const std::string path =
        std::string(CURSIV_TEST_DIR) + "/newline_conventions.pcre";

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());
    const auto result = cursiv::test::expectCleanParse(parser, text, path);
    CHECK(result.valueAs<pcre::ast::Pcre>() != nullptr);
  }

  checkReadback(parser);
  checkClasses(parser);
  checkPosixClass(parser);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("pcre_grammar_test");
}
