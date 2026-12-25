#pragma once
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "pddl/CoreServices.hpp"
#include "pddl/ast.hpp"

namespace pddl_followup {
inline void run(const pddl::PddlCoreServices& services) {
  const auto source =
      "(DEFINE (DOMAIN D) (:REQUIREMENTS :STRIPS :NON-DETERMINISTIC) "
      "(:PREDICATES (P)) (:ACTION A :PARAMETERS () "
      ":PRECONDITION (AnD) :EFFECT (ONEOF (P))))";
  const auto result = cursiv::test::expectCleanParse(*services.parser, source);
  const auto* doc = result.valueAs<pddl::ast::Document>();
  const auto* domain =
      doc ? std::get_if<pddl::ast::Domain*>(&doc->content) : nullptr;
  const auto* action =
      domain && *domain && (*domain)->structures.size() == 1
          ? std::get_if<pddl::ast::ActionDef*>(&(*domain)->structures[0])
          : nullptr;

  REQUIRE(domain);
  REQUIRE(*domain);
  CHECK((*domain)->name == "D");
  REQUIRE((*domain)->requirements.size() == 2);
  CHECK((*domain)->requirements[1] == ":NON-DETERMINISTIC");
  REQUIRE(action);
  REQUIRE(*action);
  REQUIRE((*action)->hasPrecondition);
  REQUIRE((*action)->precondition);
  REQUIRE(!(*action)->precondition->atom);
  CHECK((*action)->precondition->operands.empty());
  REQUIRE(!(*action)->precondition->isOr);
  REQUIRE((*action)->effect);
  REQUIRE((*action)->effect->isOneOf);
  REQUIRE((*action)->effect->operands.size() == 1);
  CHECK((*action)->precondition->parent == *action);
  const auto validation = cursiv::test::validationHelper(services, source);
  CHECK(validation.diagnostics.empty());
  const auto disjunction = cursiv::test::expectCleanParse(
      *services.parser,
      "(DEFINE (PROBLEM P) (:DOMAIN D) (:INIT) (:GOAL (OR)))");
  const auto* problemDoc = disjunction.valueAs<pddl::ast::Document>();
  const auto* problem =
      problemDoc ? std::get_if<pddl::ast::Problem*>(&problemDoc->content)
                 : nullptr;
  CHECK(problem && *problem && (*problem)->goal && (*problem)->goal->isOr &&
        !(*problem)->goal->atom && (*problem)->goal->operands.empty() &&
        (*problem)->goal->parent == *problem);
}
}  // namespace pddl_followup
