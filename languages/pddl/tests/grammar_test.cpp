

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_followup.hpp"
#include "native_regressions.hpp"
#include "pddl/CoreServices.hpp"
#include "pddl/ast.hpp"
#include "preference_cases.hpp"
// The grammar's smoke test: every document under tests/ and
// the example parse clean, and real field values read back --  a
// converter that silently gave the wrong value would still pass a
// structural-only check.

#include <iterator>
#include <string>
#include <variant>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace ast = pddl::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<pddl::PddlCoreServices,
                                               pddl::PddlSharedCoreServices,
                                               pddl::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "(define (domain d) (:predicates (p ?x) (q ?x)) (:derived (p ?x) (q "
        "?x)))");

    const auto* doc = r.valueAs<pddl::ast::Document>();
    const auto* domain =
        doc ? std::get_if<pddl::ast::Domain*>(&doc->content) : nullptr;
    const auto* derived =
        domain && *domain && (*domain)->structures.size() == 1
            ? std::get_if<pddl::ast::DerivedDef*>(&(*domain)->structures[0])
            : nullptr;
    REQUIRE(derived);
    REQUIRE(*derived);
    CHECK((*derived)->name == "p");
    REQUIRE((*derived)->parameters);
    REQUIRE((*derived)->parameters->untyped.size() == 1);
    CHECK((*derived)->parameters->untyped[0]->name == "?x");
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "(define (domain d) (:requirements :equality) (:predicates (p)) "
        "(:action a :parameters (?x ?y) :precondition (= ?x ?y) :effect (p)))");

    const auto* doc = r.valueAs<pddl::ast::Document>();
    const auto* domain =
        doc ? std::get_if<pddl::ast::Domain*>(&doc->content) : nullptr;
    const auto* action =
        domain && *domain && (*domain)->structures.size() == 1
            ? std::get_if<pddl::ast::ActionDef*>(&(*domain)->structures[0])
            : nullptr;
    const auto* equality =
        action && *action ? (*action)->precondition : nullptr;
    REQUIRE(equality);
    REQUIRE(equality->leftExpr);
    REQUIRE(equality->rightExpr);
    CHECK(equality->leftExpr->variable.refText == "?x");
    CHECK(equality->rightExpr->variable.refText == "?y");
    REQUIRE(!equality->leftExpr->head);
    CHECK(!equality->rightExpr->head);
  }
  // A variable list: untyped, typed, or typed groups and then untyped names.
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "(define (domain d) (:predicates (p ?a ?b) (q ?a ?b - t) (r ?a - t ?b "
        "?c)))");

    const auto* doc = r.valueAs<pddl::ast::Document>();
    const auto* domain =
        doc ? std::get_if<pddl::ast::Domain*>(&doc->content) : nullptr;
    REQUIRE(domain && *domain && (*domain)->predicates.size() == 3);
    std::string lists;
    for (const auto* predicate : (*domain)->predicates) {
      lists += predicate->name;
      for (const auto* group : predicate->parameters->groups) {
        lists += " [";
        for (const auto* variable : group->names) lists += variable->name;
        lists += "]";
      }
      for (const auto* variable : predicate->parameters->untyped) {
        lists += ' ';
        lists += variable->name;
      }
      lists += "\n";
    }
    CHECK(lists == "p ?a ?b\nq [?a?b]\nr [?a] ?b ?c\n");
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<pddl::PddlCoreServices,
                                               pddl::PddlSharedCoreServices,
                                               pddl::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;
  pddl_preference_cases::run(language.language);
  pddl_followup::run(language.language);

  const char* const docs[] = {
      CURSIV_TEST_DIR "/blocksworld-domain.pddl",
      CURSIV_TEST_DIR "/blocksworld-problem.pddl",
      CURSIV_TEST_DIR "/rover-domain.pddl",
      CURSIV_TEST_DIR "/rover-problem.pddl",
      CURSIV_EXAMPLE_DIR "/suave_domain.pddl",
  };
  std::string texts[std::size(docs)];
  for (std::size_t i = 0; i < std::size(docs); ++i)
    texts[i] = cursiv::test::readFile(docs[i]);

  cursiv::ParseResult results[std::size(docs)];
  for (std::size_t i = 0; i < std::size(docs); ++i) {
    REQUIRE(!texts[i].empty());
    results[i] = cursiv::test::expectCleanParse(parser, texts[i], docs[i]);
    REQUIRE(results[i].value != nullptr);
    const auto checked =
        cursiv::test::validationHelper(language.language, texts[i]);
    // The constraints of rover-domain.pddl name an undeclared constant.
    CHECK(checked.diagnostics.size() == (i == 2 ? 6 : 0));
  }

  // blocksworld-domain.pddl
  {
    const auto* doc = as<ast::Document>(results[0].value);
    REQUIRE(doc != nullptr);
    const auto* domain_p = std::get_if<ast::Domain*>(&doc->content);
    REQUIRE(domain_p != nullptr);
    REQUIRE(*domain_p != nullptr);
    const ast::Domain& domain = **domain_p;
    CHECK(domain.name == "blocksworld");
    REQUIRE(domain.requirements.size() == 12);
    REQUIRE(domain.types != nullptr);
    REQUIRE(domain.types->groups.size() == 1);
    REQUIRE(domain.types->groups[0]->names.size() == 2);
    CHECK(domain.types->groups[0]->names[0]->name == "block");
    REQUIRE(domain.types->groups[0]->type != nullptr);
    REQUIRE(domain.types->groups[0]->type->names.size() == 1);
    CHECK(domain.types->groups[0]->type->names[0].refText == "object");
    REQUIRE(domain.constants != nullptr);
    REQUIRE(domain.constants->groups.size() == 1);
    CHECK(domain.constants->groups[0]->names[0]->name == "ground");
    REQUIRE(domain.predicates.size() == 5);
    CHECK(domain.predicates[3]->name == "movable");
    REQUIRE(domain.predicates[3]->parameters != nullptr);
    REQUIRE(domain.predicates[3]->parameters->groups[0]->type->names.size() ==
            2);
    REQUIRE(domain.functionGroups.size() == 1);
    REQUIRE(domain.functionGroups[0]->functions.size() == 2);
    REQUIRE(!domain.functionGroups[0]->isNumberTyped);
    REQUIRE(domain.structures.size() == 3);

    const auto* pick_up = std::get_if<ast::ActionDef*>(&domain.structures[0]);
    REQUIRE(pick_up != nullptr);
    REQUIRE(*pick_up != nullptr);
    CHECK((*pick_up)->name == "pick-up");
    REQUIRE((*pick_up)->precondition != nullptr);
    REQUIRE((*pick_up)->precondition->operands.size() == 7);
    REQUIRE(!(*pick_up)->precondition->isOr);
    REQUIRE((*pick_up)->effect != nullptr);
    REQUIRE((*pick_up)->effect->operands.size() == 6);

    const auto* derived = std::get_if<ast::DerivedDef*>(&domain.structures[2]);
    REQUIRE(derived != nullptr);
    REQUIRE(*derived != nullptr);
    REQUIRE((*derived)->parameters != nullptr);
    CHECK((*derived)->parameters->groups[0]->names[0]->name == "?x");
    REQUIRE((*derived)->body != nullptr);
    CHECK((*derived)->body->operands.size() == 2);
  }

  // blocksworld-problem.pddl
  {
    const auto* doc = as<ast::Document>(results[1].value);
    const auto* problem_p = std::get_if<ast::Problem*>(&doc->content);
    REQUIRE(problem_p != nullptr);
    REQUIRE(*problem_p != nullptr);
    const ast::Problem& problem = **problem_p;
    CHECK(problem.name == "blocksworld-1");
    CHECK(problem.domainName.refText == "blocksworld");
    REQUIRE(problem.objects != nullptr);
    REQUIRE(problem.objects->groups[0]->names.size() == 3);
    REQUIRE(problem.init.size() == 8);
    const ast::InitElement& negated = *problem.init[4];
    REQUIRE(negated.literal != nullptr);
    REQUIRE(negated.literal->negated);
    REQUIRE(negated.literal->atom != nullptr);
    CHECK(negated.literal->atom->predicate.refText == "holding");
    const ast::InitElement& assign_el = *problem.init[5];
    REQUIRE(assign_el.head != nullptr);
    CHECK(assign_el.head->predicate.refText == "weight");
    REQUIRE(!assign_el.head->args.empty());
    CHECK(assign_el.head->args[0]->name.refText == "a");
    CHECK(assign_el.value == "3");
    REQUIRE(problem.goal != nullptr);
    REQUIRE(problem.goal->operands.size() == 3);
    REQUIRE(problem.hasMetric);
    CHECK(problem.metricOptimization == "minimize");
    REQUIRE(problem.metricExpr != nullptr);
    CHECK(problem.metricExpr->operands.size() == 2);
  }

  // rover-domain.pddl
  {
    const auto* doc = as<ast::Document>(results[2].value);
    const auto* domain_p = std::get_if<ast::Domain*>(&doc->content);
    REQUIRE(domain_p != nullptr);
    REQUIRE(*domain_p != nullptr);
    const ast::Domain& domain = **domain_p;
    CHECK(domain.name == "rover-transport");
    REQUIRE(domain.requirements.size() == 6);
    REQUIRE(domain.constraints != nullptr);
    CHECK(domain.constraints->op == ast::ConstraintOp::And);
    REQUIRE(domain.constraints->operands.size() == 2);
    REQUIRE(domain.structures.size() == 4);

    const auto* move =
        std::get_if<ast::DurativeActionDef*>(&domain.structures[0]);
    REQUIRE(move != nullptr);
    REQUIRE(*move != nullptr);
    CHECK((*move)->name == "move");
    REQUIRE((*move)->duration != nullptr);
    REQUIRE((*move)->duration->operands.size() == 2);
    REQUIRE((*move)->condition != nullptr);
    REQUIRE((*move)->condition->operands.size() == 4);
    REQUIRE((*move)->effect != nullptr);
    REQUIRE((*move)->effect->operands.size() == 5);

    const auto* no_op =
        std::get_if<ast::DurativeActionDef*>(&domain.structures[2]);
    REQUIRE(no_op != nullptr);
    REQUIRE(*no_op != nullptr);
    CHECK((*no_op)->name == "no-op");
    REQUIRE((*no_op)->condition == nullptr);
    REQUIRE((*no_op)->effect != nullptr);
    REQUIRE((*no_op)->effect->value != nullptr);
    REQUIRE((*no_op)->effect->value->isDuration);

    const auto* derived = std::get_if<ast::DerivedDef*>(&domain.structures[3]);
    REQUIRE(derived != nullptr);
    REQUIRE(*derived != nullptr);
    REQUIRE((*derived)->parameters->groups[0]->names.size() == 2);
    REQUIRE((*derived)->body != nullptr);
    REQUIRE((*derived)->body->atom != nullptr);
    CHECK((*derived)->body->atom->predicate.refText == "far");
  }

  // rover-problem.pddl
  {
    const auto* doc = as<ast::Document>(results[3].value);
    const auto* problem_p = std::get_if<ast::Problem*>(&doc->content);
    REQUIRE(problem_p != nullptr);
    REQUIRE(*problem_p != nullptr);
    const ast::Problem& problem = **problem_p;
    REQUIRE(problem.init.size() == 6);
    REQUIRE(problem.init[5]->isTimed);
    CHECK(problem.init[5]->timestamp == "5");

    REQUIRE(problem.constraints != nullptr);
    REQUIRE(problem.constraints->operands.size() == 11);
    const ast::PrefConstraint& reach = *problem.constraints->operands[0];
    REQUIRE(reach.isPreference);
    CHECK(reach.name == "reach-site1");
    REQUIRE(reach.constraint != nullptr);
    CHECK(reach.constraint->op == ast::ConstraintOp::Sometime);
    const ast::PrefConstraint& always = *problem.constraints->operands[2];
    REQUIRE(!always.isPreference);
    REQUIRE(always.constraint != nullptr);
    CHECK(always.constraint->op == ast::ConstraintOp::Always);

    REQUIRE(problem.metricExpr != nullptr);
    REQUIRE(problem.metricExpr->operands.size() == 2);
    const ast::Expr& nary = *problem.metricExpr->operands[0];
    REQUIRE(nary.operands.size() == 3);
    const ast::Expr& violated = *problem.metricExpr->operands[1];
    CHECK(violated.violatedName == "reach-site1");
  }

  // An unterminated document must not parse clean.
  {
    const std::string broken = "(define (domain broken) (:action";
    const cursiv::ParseResult result = parser.parse(broken, cursiv::kNoCancel);
    CHECK(result.cst().recovered() || !result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  native_regressions();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("pddl_grammar_test");
}
