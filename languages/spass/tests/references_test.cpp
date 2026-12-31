// What names link to: the symbols the file lists, and the variables of the
// quantifiers around them.

#include <algorithm>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/navigation/RenameProvider.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "spass/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<spass::SpassServices, spass::SpassSharedServices>
      language = cursiv::createLspLanguage<
          spass::SpassServices, spass::SpassSharedServices,
          spass::install_core_module, spass::install_lsp_module>();
  const spass::SpassServices& services = language.language;
};

std::string problem(std::string_view symbols, std::string_view rest) {
  return "begin_problem(t).\nlist_of_descriptions.\nname({*n*}).\n"
         "author({*a*}).\nstatus(unknown).\ndescription({*d*}).\n"
         "end_of_list.\nlist_of_symbols.\n" +
         std::string(symbols) + "\nend_of_list.\n" + std::string(rest) +
         "\nend_problem.\n";
}

std::string formulas(std::string_view body) {
  return "list_of_formulae(axioms).\nformula(" + std::string(body) +
         ").\nend_of_list.";
}

void every_kind_of_name_links() {
  const World world;
  // A predicate, a function, a sort, a variable and a sort of a variable.
  for (const auto& text : {
           problem("predicates[(<|p|>,1)].\nfunctions[a].",
                   formulas("<|>p(a)")),
           problem("functions[<|a|>].\npredicates[p].", formulas("p(<|>a)")),
           problem("functions[a].\nsorts[<|s|>].", formulas("s<|>(a)")),
           problem("predicates[(p,1)].\nsorts[<|s|>].",
                   formulas("forall([<|>s(x)], p(x))")),
           problem("predicates[(p,1)].", formulas("forall([<|x|>], p(<|>x))")),
           problem("predicates[(p,1)].\nsorts[s].",
                   formulas("forall([s(<|x|>)], p(<|>x))")),
           // The inner quantifier hides the outer one.
           problem("predicates[(p,1)].",
                   formulas("forall([x], exists([<|x|>], p(<|>x)))")),
           problem(
               "predicates[(p,1)].",
               formulas("forall([<|x|>], and(exists([x], p(x)), p(<|>x)))")),
           problem("predicates[(P,1)].\nsorts[<|s|>].",
                   "list_of_declarations.\nsubsort(<|>s, P).\nend_of_list."),
       })
    ct::expectGoToDefinition(world.services, {.text = text});
  ct::expectFindReferences(
      world.services,
      {.text = problem("functions[(<|f|>,1)].\npredicates[(p,1)].\nsorts[s].",
                       "list_of_declarations.\nsort s generated_by [<|f|>].\n"
                       "forall([x], p(<|f|>(<|f<|>|>(x)))).\nend_of_list."),
       .includeDeclaration = true});
}

void rename_keeps_to_the_name() {
  const World world;
  ct::expectRename(
      world.services,
      {.text = problem("functions[(a,0)].\nsorts[<|nat|>].",
                       "list_of_declarations.\n<|nat|>(a).\n"
                       "forall([<|na<|>t|>(x)], <|nat|>(x)).\nend_of_list."),
       .newName = "num"});
  ct::expectRename(
      world.services,
      {.text = problem("predicates[(p,1)].",
                       formulas("forall([<|x|>], and(p(<|<|>x|>), p(<|x|>)))")),
       .newName = "y"});
  // A predicate that is also listed as a sort is one symbol.
  ct::expectRename(
      world.services,
      {.text = problem("functions[a].\npredicates[(<|s|>,1)].\nsorts[<|s|>].",
                       formulas("<|<|>s|>(a)")),
       .newName = "t"});
  ct::expectRename(
      world.services,
      {.text =
           problem("functions[a].\npredicates[(<|s|>,1)].\nsorts[<|<|>s|>].",
                   formulas("<|s|>(a)")),
       .newName = "t"});
  // A connective is no name.
  const auto document = ct::parseHelper(
      world.services, problem("predicates[p].", formulas("and(p, p)")));
  const auto at = static_cast<cursiv::TextOffset>(
      document->textDocument().getText().find("and("));
  CHECK(!world.services.renameProvider->prepareRename(
      *document, document->textDocument().positionAt(at, cursiv::kNoCancel),
      cursiv::kNoCancel));
}

// The label of a proof is not the symbol of the same name.
void labels_are_not_symbols() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text =
           problem("functions[(<|a<|>|>,0)].\npredicates[(p,1)].",
                   "list_of_proof(SPASS).\nstep(a,p(<|a|>),Rew,[a],[a:a]).\n"
                   "end_of_list."),
       .includeDeclaration = true});
  ct::expectFindReferences(
      world.services,
      {.text = problem("predicates[(<|p<|>|>,0)].",
                       "list_of_proof(SPASS).\nstep(p,or(<|p|>),Rew,[p]).\n"
                       "end_of_list."),
       .includeDeclaration = true});
}

void unknown_names_are_errors() {
  const World world;
  const auto result = ct::validationHelper(
      world.services,
      problem("functions[a].\npredicates[p].\nsorts[s].",
              "list_of_declarations.\npredicate(other, s).\n"
              "sort s generated_by [g].\nsubsort(t, s).\nend_of_list.\n" +
                  formulas("and(r(a), p(x), forall([u(y)], a(s)))")));
  std::vector<std::string> names;
  for (const auto& diagnostic : result.diagnostics) {
    CHECK(diagnostic.severity == cursiv::DiagnosticSeverity::Error);
    const auto quote = diagnostic.message.find('\'');
    names.push_back(diagnostic.message.substr(quote));
  }
  std::ranges::sort(names);
  CHECK(names == (std::vector<std::string>{"'a'.", "'g'.", "'r'.", "'s'.",
                                           "'t'.", "'u'.", "'x'."}));
}

void what_needs_no_declaration() {
  const World world;
  // A clause written with `||` declares its variables, and a file without a
  // list of symbols may be included by another.
  CHECK(ct::validationHelper(
            world.services,
            problem("predicates[p].",
                    "list_of_clauses(axioms,cnf).\n"
                    "clause(p(X) || p(Y) -> equal(X,Y), c).\nend_of_list."))
            .diagnostics.empty());
  // Its predicates and the functions it applies are not variables.
  CHECK(ct::validationHelper(world.services,
                             problem("predicates[p].",
                                     "list_of_clauses(axioms,cnf).\n"
                                     "clause(|| q -> p(g(X)), c).\n"
                                     "end_of_list."))
            .diagnostics.size() == 2);
  CHECK(ct::validationHelper(world.services,
                             "begin_problem(t).\nlist_of_descriptions.\n"
                             "name({*n*}).\nauthor({*a*}).\n"
                             "status(unknown).\ndescription({*d*}).\n"
                             "end_of_list.\nlist_of_formulae(axioms).\n"
                             "formula(p(a)).\nend_of_list.\nend_problem.")
            .diagnostics.empty());
}

void completion_offers_what_fits() {
  const World world;
  ct::TestWorkspace files(*world.language.shared);
  files.parse({{"file:///other.spass", problem("predicates[elsewhere].", "")}},
              cursiv::kNoCancel);
  const auto offers = [&](std::string body, std::vector<const char*> yes,
                          std::vector<const char*> no) {
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text =
                problem("functions[fun].\npredicates[pred].", formulas(body)),
            .assertion = [&](const auto& list) {
              for (const auto* name : yes) CHECK(ct::offers(list, name));
              for (const auto* name : no) CHECK(!ct::offers(list, name));
            }});
  };
  offers("and(<|>)", {"pred"}, {"fun", "elsewhere"});
  offers("forall([var], pred(<|>))", {"fun", "var"}, {"pred"});
}

// lattice_orders.spass writes `function(...)`, which is no declaration of DFG.
void the_examples_link() {
  const World world;
  for (const auto* const file : {"pelleter_57.spass", "res_proof.spass",
                                 "sort_decls.spass", "lattice_orders.spass"}) {
    const auto result = ct::validationHelper(
        world.services,
        ct::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/" + file));
    CHECK(result.diagnostics.size() ==
          (std::string_view(file) == "lattice_orders.spass" ? 3 : 0));
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  every_kind_of_name_links();
  rename_keeps_to_the_name();
  labels_are_not_symbols();
  unknown_names_are_errors();
  what_needs_no_declaration();
  completion_offers_what_fits();
  the_examples_link();
  return ct::report("spass_references_test");
}
