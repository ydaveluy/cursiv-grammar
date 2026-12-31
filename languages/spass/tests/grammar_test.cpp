// The smoke test of the language: every corpus document parses clean, a
// grammar of our own exercises what the corpus never does, and res_proof is
// read back field by field to catch a converter that silently mismaps its
// value.

#include <cstdint>
#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "plain_clauses.hpp"
#include "spass/CoreServices.hpp"
#include "spass/ast.hpp"

namespace {

const char* const kExamples[] = {
    "lattice_orders.spass",
    "pelleter_57.spass",
    "res_proof.spass",
    "sort_decls.spass",
};

void the_examples_parse() {
  const auto language = cursiv::createLanguage<spass::SpassCoreServices,
                                               spass::SpassSharedCoreServices,
                                               spass::install_core_module>();
  check_plain_clauses(language);

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<spass::ast::Problem>();
    CHECK(root != nullptr);
  }

  // Fresh SPASS 3.9 controls: underscores, digit-leading/numeric symbols,
  // native line comments, and the two reserved quantifiers.
  const auto source = [](std::string_view name, std::string_view term) {
    return "% comment\n"
           "begin_problem(test_1).\nlist_of_descriptions.\n"
           "name({*Test*}).\nauthor({*Audit*}).\nstatus(unknown).\n"
           "description({*Syntax*}).\nend_of_list.\nlist_of_symbols.\n"
           "functions[(" +
           std::string(name) +
           ",0)].\n"
           "predicates[(p,1),(somequant,2)].\nend_of_list.\n"
           "list_of_formulae(axioms).\nformula(" +
           std::string(term) + ").\nend_of_list.\nend_problem. % EOF comment";
  };
  for (const auto name : {"_a", "a_b", "1_a", "123"}) {
    const auto text = source(name, "p(" + std::string(name) + ")");
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto* root = static_cast<const spass::ast::Problem*>(parsed.value);
    REQUIRE(root);
    CHECK((**root->logicalPart->symbols).functions[0]->name == name);
  }
  for (const auto term :
       {"nor(p(a),p(a))", "nand(p(a),p(a))", "xor(p(a),p(a))", "true",
        "not(p(a))", "implies(p(a),p(a))", "equal(a,a)"}) {
    const auto text = source("a", term);
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
  }
  for (const auto& text :
       {source("a-b", "p(a-b)"), source("a", "somequant([X],p(X))"),
        source("set_DomPred", "p(a)"), source("MIN", "p(a)"), source("a", ""),
        source("forall", "p(forall)"), source("a", "not"),
        source("a", "not(p(a),p(a))"), source("a", "implies(p(a))"),
        source("a", "implies(p(a),p(a),p(a))"), source("a", "equal(a,a,a)")}) {
    const auto parsed =
        language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }

  // Digits alone are a number in a proof and a name in a label or an argument.
  {
    auto text = source("a", "p(a),7");
    text.insert(text.find("end_problem."),
                "list_of_proof(SPASS).\n"
                "step(-1,p(a),Rew,[1a,2,p(3)],[x:4,y:4a]).\nend_of_list.\n");
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* root = parsed.valueAs<spass::ast::Problem>();
    REQUIRE(root != nullptr);
    const auto& part = *root->logicalPart;
    CHECK(part.formulaLists[0]->formulas[0]->label ==
          spass::ast::Label(std::string_view("7")));
    const auto& step = *part.proofLists[0]->steps[0];
    CHECK(step.reference == spass::ast::RefVal(std::int64_t{-1}));
    const auto& parents = step.parents->items;
    REQUIRE(parents.size() == 3);
    const auto* name = std::get_if<spass::ast::Term*>(&parents[0]);
    REQUIRE(name != nullptr);
    CHECK(cursiv::ast_cast<spass::ast::AppTerm>(*name)->symbol.refText == "1a");
    CHECK(parents[1] == spass::ast::RefVal(std::int64_t{2}));
    const auto* call = std::get_if<spass::ast::Term*>(&parents[2]);
    REQUIRE(call != nullptr);
    const auto& args = cursiv::ast_cast<spass::ast::AppTerm>(*call)->args;
    REQUIRE(args.size() == 1);
    CHECK(cursiv::ast_cast<spass::ast::AppTerm>(args[0])->symbol.refText ==
          "3");
    const auto& entries = step.assoc->entries;
    REQUIRE(entries.size() == 2);
    CHECK(entries[0]->value == spass::ast::ValueVal(std::int64_t{4}));
    CHECK(std::holds_alternative<spass::ast::Term*>(entries[1]->value));
  }

  for (const std::string_view rule :
       {"App", "Res", "CRW", "AED", "MRR", "Def"}) {
    auto text = source("a", "p(a)");
    text.insert(text.find("end_problem."),
                "list_of_proof(SPASS).\nstep(1,p(a)," + std::string(rule) +
                    ",[1]).\nend_of_list.\n");
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* root = parsed.valueAs<spass::ast::Problem>();
    REQUIRE(root != nullptr);
    const auto& step = *root->logicalPart->proofLists[0]->steps[0];
    const auto* name = std::get_if<std::string_view>(&step.ruleAppl);
    CHECK(name != nullptr && *name == rule);
  }

  // features.spass covers pred_decl, gen_decl, settings, dnf clauses, the
  // arity sentinel and assoc lists -- none of which the corpus exercises.
  {
    const std::string text = cursiv::test::readFile(CURSIV_FEATURES_SAMPLE);
    REQUIRE(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<spass::ast::Problem>();
    REQUIRE(root != nullptr);

    const auto& problem = *root;
    const spass::ast::LogicalPart& lp = *problem.logicalPart;
    REQUIRE(lp.declarations.has_value());
    REQUIRE((*lp.declarations)->declarations.size() == 4);
    REQUIRE(lp.clauseLists.size() == 2);
    REQUIRE(lp.clauseLists[0]->isDnf);
    REQUIRE(!lp.clauseLists[1]->isDnf);
    REQUIRE(lp.clauseLists[0]->clauses.size() == 2);
    REQUIRE(lp.clauseLists[1]->clauses.size() == 1);
    for (const auto* list : lp.clauseLists) {
      for (const auto* entry : list->clauses) {
        REQUIRE(entry->clause);
        CHECK((**entry->clause).isDnf == list->isDnf);
      }
    }
    CHECK(problem.settings.size() == 2);
  }

  // res_proof.spass, read back field by field.
  const std::string text = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/res_proof.spass");
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto& problem = *static_cast<const spass::ast::Problem*>(result.value);

  CHECK(problem.name == "ProofDemo");

  const spass::ast::Description& desc = *problem.description;
  CHECK(desc.status == spass::ast::LogState::unsatisfiable);
  REQUIRE(desc.name.has_value());
  CHECK(*desc.name == "test.dfg");
  REQUIRE(desc.author.has_value());
  CHECK(*desc.author == "SPASS");

  const spass::ast::LogicalPart& lp = *problem.logicalPart;
  REQUIRE(lp.symbols.has_value());
  const spass::ast::SymbolList& symbols = **lp.symbols;
  REQUIRE(symbols.functions.size() == 1);
  CHECK(symbols.functions[0]->name == "skf1");
  REQUIRE(symbols.functions[0]->arity.has_value());
  CHECK(*symbols.functions[0]->arity == 1);
  REQUIRE(symbols.predicates.size() == 1);
  CHECK(symbols.predicates[0]->name == "P");
  CHECK(*symbols.predicates[0]->arity == 2);

  REQUIRE(lp.proofLists.size() == 1);
  const spass::ast::ProofList& proof = *lp.proofLists[0];
  REQUIRE(proof.proofType.has_value());
  CHECK(*proof.proofType == "SPASS");
  REQUIRE(proof.steps.size() == 10);

  const spass::ast::Step& step0 = *proof.steps[0];
  const auto* const ref = std::get_if<std::int64_t>(&step0.reference);
  REQUIRE(ref != nullptr);
  CHECK(*ref == 10);
  const auto* const rule = std::get_if<std::string_view>(&step0.ruleAppl);
  REQUIRE(rule != nullptr);
  CHECK(*rule == "SpR");
  REQUIRE(step0.parents != nullptr);
  REQUIRE(step0.parents->items.size() == 2);
  const auto* const p0 = std::get_if<std::int64_t>(&step0.parents->items[0]);
  const auto* const p1 = std::get_if<std::int64_t>(&step0.parents->items[1]);
  REQUIRE(p0 != nullptr);
  CHECK(*p0 == 3);
  REQUIRE(p1 != nullptr);
  CHECK(*p1 == 1);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("spass_grammar_test");
}
