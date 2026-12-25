// The grammar lane: every document under example/ parses clean (no repair,
// no diagnostic), and one of them is read back field by field -- a
// structural check alone would miss a converter that silently returns the
// wrong value.

#include <filesystem>
#include <string>
#include <vector>

#include "acme/CoreServices.hpp"
#include "acme/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

// SabPerformanceFamily.acme: one family, a Record property type nested
// inside another, a component with a named-type property.
void checkReadback(const cursiv::Parser& parser) {
  const std::string path =
      std::string(CURSIV_EXAMPLE_DIR) + "/SabPerformanceFamily.acme";

  const std::string text = cursiv::test::readFile(path);
  CHECK(!text.empty());

  const auto result = cursiv::test::expectCleanParse(parser, text, path);
  const auto* const unit = result.valueAs<acme::ast::CompUnit>();
  REQUIRE(unit != nullptr);
  REQUIRE(unit->decls.size() == 1);

  REQUIRE(unit->decls[0]->type == &cursiv::kAstTypeTag<acme::ast::FamilyDecl>);
  const auto& family =
      *static_cast<const acme::ast::FamilyDecl*>(unit->decls[0]);
  CHECK(family.name == "PerformanceFamily");
  REQUIRE(family.members.size() == 3);

  const acme::ast::PropertyTypeDecl* normalDist = nullptr;
  const acme::ast::ComponentTypeDecl* performingComponent = nullptr;
  for (acme::ast::Member* const member : family.members) {
    if (member->type == &cursiv::kAstTypeTag<acme::ast::PropertyTypeDecl>) {
      auto* const decl = static_cast<acme::ast::PropertyTypeDecl*>(member);
      if (decl->name == "NormalDistribution") normalDist = decl;
    } else if (member->type ==
               &cursiv::kAstTypeTag<acme::ast::ComponentTypeDecl>) {
      performingComponent = static_cast<acme::ast::ComponentTypeDecl*>(member);
    }
  }
  REQUIRE(normalDist != nullptr);
  REQUIRE(performingComponent != nullptr);

  REQUIRE(normalDist->type->type ==
          &cursiv::kAstTypeTag<acme::ast::PropTypeRecord>);
  const auto& record =
      *static_cast<const acme::ast::PropTypeRecord*>(normalDist->type);
  REQUIRE(record.fields.size() == 2);
  CHECK(record.fields[0]->name == "mean");
  CHECK(record.fields[1]->name == "stddev");
  for (const acme::ast::PropTypeField* const field : record.fields) {
    REQUIRE(field->type->type ==
            &cursiv::kAstTypeTag<acme::ast::PropTypeSimple>);
    const auto& simple =
        *static_cast<const acme::ast::PropTypeSimple*>(field->type);
    CHECK(simple.kind == "float");
  }

  REQUIRE(performingComponent->members.size() == 1);
  const auto& latency = *static_cast<const acme::ast::PropertyDecl*>(
      performingComponent->members[0]);
  CHECK(latency.name == "latency");
  REQUIRE(latency.type->type == &cursiv::kAstTypeTag<acme::ast::PropTypeRef>);
  CHECK(static_cast<const acme::ast::PropTypeRef*>(latency.type)->name ==
        "Performance");
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<acme::AcmeCoreServices,
                                               acme::AcmeSharedCoreServices,
                                               acme::install_core_module>();
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "System Native = { Property scale : Float = 6.023e23; "
        "Property enabled : Boolean = true; "
        "Representation R = { System Inner = {}; }; };");

    const auto* unit = result.valueAs<acme::ast::CompUnit>();
    const auto* system =
        unit && unit->decls.size() == 1
            ? cursiv::ast_cast<acme::ast::SystemDecl>(unit->decls[0])
            : nullptr;
    REQUIRE(system);
    REQUIRE(system->members.size() == 3);
    const auto* scale =
        cursiv::ast_cast<acme::ast::PropertyDecl>(system->members[0]);
    const auto* value = scale ? std::get_if<double>(&scale->value) : nullptr;
    const auto* enabled =
        cursiv::ast_cast<acme::ast::PropertyDecl>(system->members[1]);
    const auto* type =
        enabled ? cursiv::ast_cast<acme::ast::PropTypeSimple>(enabled->type)
                : nullptr;
    const auto* representation =
        cursiv::ast_cast<acme::ast::RepresentationDecl>(system->members[2]);
    REQUIRE(value);
    CHECK(*value == 6.023e23);
    REQUIRE(type);
    CHECK(type->kind == "Boolean");
    REQUIRE(representation);
    CHECK(representation->label == "R");
    REQUIRE(representation->system);
    CHECK(representation->system->name == "Inner");
  }
  // A closing brace takes one `;`, and the body of a quantifier or of a set
  // builder every operator after it.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "system S = { component c = { port p = {}; };; component d = {} "
        "invariant forall x in s | a == b and c -> d; "
        "invariant (forall x in s | a) -> {select y in t | b or c} and e; };");
    const auto* unit = result.valueAs<acme::ast::CompUnit>();
    const auto* system =
        unit && unit->decls.size() == 1
            ? cursiv::ast_cast<acme::ast::SystemDecl>(unit->decls[0])
            : nullptr;
    REQUIRE(system);
    REQUIRE(system->members.size() == 5);
    const auto* component =
        cursiv::ast_cast<acme::ast::ComponentDecl>(system->members[0]);
    REQUIRE(component);
    CHECK(component->members.size() == 1);
    CHECK(cursiv::ast_cast<acme::ast::ComponentDecl>(system->members[2]));
    std::vector<const acme::ast::DRExpr*> rules;
    for (const std::size_t i : {1, 3, 4}) {
      const auto* rule =
          cursiv::ast_cast<acme::ast::DesignRuleDecl>(system->members[i]);
      REQUIRE(rule);
      rules.push_back(rule->expr);
    }
    CHECK(rules[0] == nullptr);
    const auto* all = cursiv::ast_cast<acme::ast::DRQuantified>(rules[1]);
    REQUIRE(all);
    const auto* body = cursiv::ast_cast<acme::ast::DRBinary>(all->body);
    REQUIRE(body);
    CHECK(body->op == acme::ast::DROp::implies);
    const auto* implies = cursiv::ast_cast<acme::ast::DRBinary>(rules[2]);
    REQUIRE(implies);
    REQUIRE(implies->op == acme::ast::DROp::implies);
    CHECK(cursiv::ast_cast<acme::ast::DRQuantified>(implies->left));
    const auto* both = cursiv::ast_cast<acme::ast::DRBinary>(implies->right);
    REQUIRE(both);
    CHECK(both->op == acme::ast::DROp::logical_and);
    const auto* set = cursiv::ast_cast<acme::ast::DRSetBuilder>(both->left);
    REQUIRE(set);
    const auto* either = cursiv::ast_cast<acme::ast::DRBinary>(set->body);
    REQUIRE(either);
    CHECK(either->op == acme::ast::DROp::logical_or);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "family F = { final public component type C; }");

    const acme::ast::ComponentTypeDecl* declaration = nullptr;
    for (const auto* node : result.nodes()) {
      if (const auto* value =
              cursiv::ast_cast<acme::ast::ComponentTypeDecl>(node))
        declaration = value;
    }
    REQUIRE(declaration);
    REQUIRE(declaration->modifiers.size() == 2);
    const auto invalid = cursiv::test::validationHelper(
        language.language, "family F = { PUBLIC public component type C; }");
    CHECK(invalid.diagnostics.size() == 1);
  }

  const cursiv::Parser& parser = *language.language.parser;

  std::vector<std::string> examples;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".acme")
        examples.push_back(entry.path().string());
  REQUIRE(!examples.empty());

  for (const std::string& path : examples) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const auto result = cursiv::test::expectCleanParse(parser, text, path);
    CHECK(result.valueAs<acme::ast::CompUnit>() != nullptr);
  }

  checkReadback(parser);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("acme_grammar_test");
}
