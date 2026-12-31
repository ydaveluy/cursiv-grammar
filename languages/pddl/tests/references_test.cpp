// What names link to: the declarations of the file, and for a problem those of
// its domain.

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "pddl/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<pddl::PddlServices, pddl::PddlSharedServices> language =
      cursiv::createLspLanguage<pddl::PddlServices, pddl::PddlSharedServices,
                                pddl::install_core_module,
                                pddl::install_lsp_module>();
  const pddl::PddlServices& services = language.language;
};

void every_kind_of_name_links() {
  const World world;
  for (const auto* const text : {
           // A predicate, a type, a constant and a function, in any case.
           "(define (domain d) (:types <|block|> - object)\n"
           " (:predicates (on ?x - BL<|>ock)))",
           "(define (domain d) (:constants <|table|>)\n"
           " (:predicates (p ?x)) (:action a :parameters ()\n"
           "  :effect (p Ta<|>ble)))",
           "(define (domain d) (:predicates (<|On|> ?x ?y))\n"
           " (:action a :parameters (?b) :effect (not (o<|>n ?b ?b))))",
           "(define (domain d) (:functions (<|cost|>))\n"
           " (:action a :parameters () :effect (increase (Co<|>st) 1)))",
           // A type is not a constant of the same name, and the other way.
           "(define (domain d) (:types <|room|>) (:constants room - object)\n"
           " (:predicates (p ?x - ro<|>om)))",
           "(define (domain d) (:types room) (:constants <|room|>)\n"
           " (:predicates (p ?x)) (:action a :parameters ()\n"
           "  :effect (p ro<|>om)))",
           // A term is a constant or a function, not a predicate.
           "(define (domain d) (:constants <|room|>) (:predicates (room ?x))\n"
           " (:action a :parameters (?x) :precondition (= ?x ro<|>om)))",
           // The variable of a quantifier hides the parameter.
           "(define (domain d) (:predicates (p ?x))\n"
           " (:action a :parameters (?x)\n"
           "  :precondition (forall (<|?x|>) (p ?<|>x))))",
           "(define (domain d) (:predicates (p ?x))\n"
           " (:action a :parameters (<|?x|>)\n"
           "  :precondition (and (forall (?x) (p ?x)) (p ?<|>x))))",
       })
    ct::expectGoToDefinition(world.services, {.text = text});
  ct::expectFindReferences(
      world.services, {.text = "(define (domain d) (:predicates (<|far|> ?x))\n"
                               " (:derived (<|far|> ?x) (<|f<|>ar|> ?x)))",
                       .includeDeclaration = true});
}

void rename_keeps_to_the_name() {
  const World world;
  ct::expectRename(
      world.services,
      {.text = "(define (domain d) (:predicates (<|on|> ?x) (off ?x))\n"
               " (:derived (<|on|> ?x) (off ?x))\n"
               " (:action a :parameters (?b)\n"
               "  :effect (and (<|o<|>n|> ?b) (off ?b))))",
       .newName = "above"});
  ct::expectRename(
      world.services,
      {.text = "(define (domain d) (:types <|block|> - object\n"
               "  cube - <|block|>) (:predicates (p ?x - <|Bl<|>ock|>)))",
       .newName = "brick"});
  // A type with two supertypes is listed twice.
  ct::expectRename(
      world.services,
      {.text = "(define (domain d) (:types <|car|> - a <|car|> - b)\n"
               " (:predicates (p ?x - <|c<|>ar|>)))",
       .newName = "bus"});
}

void unknown_names_are_warnings() {
  const World world;
  const auto result = ct::validationHelper(
      world.services,
      "(define (domain d) (:predicates (p ?x - ghost)) (:action a\n"
      " :parameters (?x) :precondition (= ?y (f z))\n"
      " :effect (and (q ?x) (increase (total-time) 1))))");
  std::vector<std::string> messages;
  for (const auto& diagnostic : result.diagnostics) {
    CHECK(diagnostic.severity == cursiv::DiagnosticSeverity::Warning);
    messages.push_back(diagnostic.message);
  }
  std::ranges::sort(messages);
  const std::string prefix = "Could not resolve reference to ";
  CHECK(messages == (std::vector<std::string>{
                        prefix + "FunctionDecl named 'f'.",
                        prefix + "Name named '?y'.",
                        prefix + "Name named 'z'.",
                        prefix + "Predicate named 'q'.",
                    }));
}

void a_problem_reads_its_domain() {
  const World world;
  ct::TestWorkspace files(*world.language.shared);
  files.parse(
      {{"file:///domain.pddl",
        "(define (domain <|d:blocks|>) (:types <|type:block|>)\n"
        " (:constants <|floor:floor|>) (:predicates (<|on:on|> ?x ?y)))"},
       {"file:///other.pddl",
        "(define (domain other) (:predicates (under ?x)))"},
       {"file:///problem.pddl",
        "(define (problem p) (:domain <|d>Blocks) (:objects a - "
        "<|type>block)\n"
        " (:init (<|on>on a <|floor>floor)) (:goal (under a)))"}},
      cursiv::kNoCancel, {.validation = true});
  for (const auto* const label : {"d", "type", "on", "floor"})
    files.expectDefinition("file:///problem.pddl", label, cursiv::kNoCancel);
  ct::expectIssue(
      *files.at("file:///problem.pddl").document,
      {.message = "Could not resolve reference to Predicate named 'under'."});
  CHECK(files.at("file:///problem.pddl").document->diagnostics.size() == 1);
}

// The second problem has the name of its domain.
void a_problem_takes_the_domain_of_its_folder() {
  const World world;
  ct::TestWorkspace files(*world.language.shared);
  files.parse(
      {{"file:///a/domain.pddl", "(define (domain d) (:predicates (at ?x)))"},
       {"file:///b/domain.pddl",
        "(define (domain d) (:predicates (<|at:at|> ?x) (plane ?x)))"},
       {"file:///c/problem.pddl",
        "(define (problem q) (:domain d) (:objects o) (:init (at o))\n"
        " (:goal (at o)))"},
       {"file:///b/problem.pddl",
        "(define (problem d) (:domain d) (:objects o)\n"
        " (:init (plane o)) (:goal (<|at>at o)))"}},
      cursiv::kNoCancel, {.validation = true});
  files.expectDefinition("file:///b/problem.pddl", "at", cursiv::kNoCancel);
  CHECK(files.at("file:///b/problem.pddl").document->diagnostics.empty());
  // A folder without a domain takes one from elsewhere.
  CHECK(files.at("file:///c/problem.pddl").document->diagnostics.empty());
}

// One domain file for each problem of a folder, all of one domain name.
void a_problem_takes_the_domain_named_like_it() {
  const World world;
  ct::TestWorkspace files(*world.language.shared);
  files.parse(
      {{"file:///a/p01-domain.pddl", "(define (domain d) (:predicates (one)))"},
       {"file:///a/p02-domain.pddl",
        "(define (domain <|d:d|>) (:predicates (<|two:two|>)))"},
       {"file:///a/p02.pd/domain.pddl",
        "(define (domain d) (:predicates (one)))"},
       {"file:///a/p02.pddl",
        "(define (problem p) (:domain <|d>d) (:init (<|two>two)) "
        "(:goal (two)))"}},
      cursiv::kNoCancel, {.validation = true});
  for (const auto* const label : {"d", "two"})
    files.expectDefinition("file:///a/p02.pddl", label, cursiv::kNoCancel);
  CHECK(files.at("file:///a/p02.pddl").document->diagnostics.empty());
}

void a_problem_without_its_domain_stays_quiet() {
  const World world;
  CHECK(ct::validationHelper(
            world.services,
            "(define (problem p) (:domain away) (:objects a - t)\n"
            " (:init (on a b)) (:goal (forall (?x) (on ?x c))))")
            .diagnostics.empty());
}

void completion_offers_what_fits() {
  const World world;
  ct::TestWorkspace files(*world.language.shared);
  files.parse({{"file:///domain.pddl",
                "(define (domain d) (:types box) (:constants floor)\n"
                " (:predicates (on ?x ?y)))"},
               {"file:///away/other.pddl",
                "(define (domain other) (:predicates (elsewhere)))"}},
              cursiv::kNoCancel);
  const auto offers = [&](std::string text, std::vector<const char*> yes,
                          std::vector<const char*> no) {
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{.text = std::move(text),
                                       .assertion = [&](const auto& list) {
                                         for (const auto* name : yes)
                                           CHECK(ct::offers(list, name));
                                         for (const auto* name : no)
                                           CHECK(!ct::offers(list, name));
                                       }});
  };
  offers("(define (problem p) (:domain <|>) (:init) (:goal (and)))",
         {"d", "other"}, {});
  const std::string problem = "(define (problem p) (:domain d) (:objects a) ";
  offers(problem + "(:init (<|>)) (:goal (and)))", {"on"},
         {"floor", "elsewhere"});
  offers(problem + "(:init (on <|>)) (:goal (and)))", {"a", "floor"},
         {"box", "on"});
  offers(
      "(define (problem p) (:domain d) (:objects a - <|>) (:init)"
      " (:goal (and)))",
      {"box"}, {"a", "floor"});
}

// The constraints of rover-domain.pddl name a constant that it never declares.
void the_examples_link() {
  const World world;
  for (const auto* const file : {CURSIV_TEST_DIR "/blocksworld-domain.pddl",
                                 CURSIV_TEST_DIR "/rover-domain.pddl",
                                 CURSIV_EXAMPLE_DIR "/suave_domain.pddl"}) {
    const auto result =
        ct::validationHelper(world.services, ct::readFile(file));
    for (const auto& diagnostic : result.diagnostics)
      CHECK(diagnostic.message ==
            "Could not resolve reference to Name named 'loc1'.");
    CHECK(result.diagnostics.empty() ==
          !std::string_view(file).ends_with("rover-domain.pddl"));
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  every_kind_of_name_links();
  rename_keeps_to_the_name();
  unknown_names_are_warnings();
  a_problem_reads_its_domain();
  a_problem_takes_the_domain_of_its_folder();
  a_problem_takes_the_domain_named_like_it();
  a_problem_without_its_domain_stays_quiet();
  completion_offers_what_fits();
  the_examples_link();
  return ct::report("pddl_references_test");
}
