#include "audit_regressions.hpp"
// The smoke test of the language: every corpus document parses clean, a few
// are read back field by field against the corpus's own recorded parse
// trees, and a coverage document of our own exercises what the corpus never
// does (isotopes, charges, ring-closure digits, chirality tags, the
// remaining bond kinds, the wildcard atom, disconnection, and the
// terminator).

#include <optional>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "smiles/CoreServices.hpp"
#include "smiles/ast.hpp"

namespace {

const char* const kExamples[] = {
    "biphenyl.smi",  "dinitrogen.smi",  "hydronium.smi",    "hydroxide.smi",
    "imidazole.smi", "mequitazine.smi", "methane.smi",      "MIC.smi",
    "nicotine.smi",  "scandium.smi",    "sulfercarbon.smi", "uranium.smi",
};

// One (bond-before, atom) pair per position of a flat chain with no
// branches: `first` carries no bond.
struct Flat {
  std::vector<std::optional<smiles::ast::Bond>> bonds;
  std::vector<smiles::ast::Atom*> atoms;
};

Flat flatten(const smiles::ast::Chain& chain) {
  Flat flat;
  flat.bonds.push_back(std::nullopt);
  flat.atoms.push_back(chain.first->atom);
  for (const smiles::ast::ChainLink* const link : chain.rest) {
    flat.bonds.push_back(link->bond);
    flat.atoms.push_back(link->atom->atom);
  }
  return flat;
}

template <class T>
std::vector<const T*> suffixes(const smiles::ast::BranchedAtom& atom) {
  std::vector<const T*> values;
  for (const auto* suffix : atom.suffixes)
    if (const auto* value = cursiv::ast_cast<T>(suffix))
      values.push_back(value);
  return values;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<smiles::SmilesCoreServices,
                                               smiles::SmilesSharedCoreServices,
                                               smiles::install_core_module>();

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<smiles::ast::Smiles>();
    REQUIRE(root != nullptr);

    const auto& doc = *root;
    REQUIRE(doc.chain != nullptr);
    CHECK(doc.chain->first != nullptr);
  }

  // dinitrogen.smi: `N#N` -- reference tree
  // `(chain (branched_atom (atom N)) (bond #) (branched_atom (atom N)))`:
  // two atoms, one triple bond between them.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_EXAMPLE_DIR) + "/dinitrogen.smi");
    const cursiv::ParseResult r =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& doc = *static_cast<const smiles::ast::Smiles*>(r.value);
    const Flat flat = flatten(*doc.chain);
    REQUIRE(flat.atoms.size() == 2);
    CHECK(flat.atoms[0]->symbol == "N");
    CHECK(flat.atoms[1]->symbol == "N");
    REQUIRE(flat.bonds[1].has_value());
    CHECK(*flat.bonds[1] == smiles::ast::Bond::Triple);
  }

  // MIC.smi: `CN=C=O` -- reference tree has C, N, =, C, =, O: the C-N bond
  // is implicit (organic subset default), the other two are explicit `=`.
  {
    const std::string text =
        cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/MIC.smi");
    const cursiv::ParseResult r =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& doc = *static_cast<const smiles::ast::Smiles*>(r.value);
    const Flat flat = flatten(*doc.chain);
    REQUIRE(flat.atoms.size() == 4);
    REQUIRE(!flat.bonds[1].has_value());
    REQUIRE(flat.bonds[2].has_value());
    CHECK(*flat.bonds[2] == smiles::ast::Bond::Double);
    REQUIRE(flat.bonds[3].has_value());
    CHECK(*flat.bonds[3] == smiles::ast::Bond::Double);
  }

  // hydronium.smi: `[OH3+]` -- one bracket atom, symbol O, hcount 3, charge
  // +1 (the bare sign).
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_EXAMPLE_DIR) + "/hydronium.smi");
    const cursiv::ParseResult r =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& doc = *static_cast<const smiles::ast::Smiles*>(r.value);
    const smiles::ast::Atom& atom = *doc.chain->first->atom;
    REQUIRE(atom.bracket);
    CHECK(atom.symbol == "O");
    REQUIRE(atom.hcount.has_value());
    CHECK(*atom.hcount == "H3");
    REQUIRE(atom.charge.has_value());
    CHECK(*atom.charge == "+");
  }

  // hydroxide.smi: `[OH-]` -- hcount with no digit (1), charge -1.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_EXAMPLE_DIR) + "/hydroxide.smi");
    const cursiv::ParseResult r =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& doc = *static_cast<const smiles::ast::Smiles*>(r.value);
    const smiles::ast::Atom& atom = *doc.chain->first->atom;
    REQUIRE(atom.hcount.has_value());
    CHECK(*atom.hcount == "H");
    REQUIRE(atom.charge.has_value());
    CHECK(*atom.charge == "-");
  }

  // biphenyl.smi: `c1ccccc1-c2ccccc2` -- 12 atoms, one explicit `-` bond
  // between the two rings, four ring-closure digits total.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_EXAMPLE_DIR) + "/biphenyl.smi");
    const cursiv::ParseResult r =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& doc = *static_cast<const smiles::ast::Smiles*>(r.value);
    const Flat flat = flatten(*doc.chain);
    REQUIRE(flat.atoms.size() == 12);
    int explicitBonds = 0;
    for (const auto& b : flat.bonds)
      if (b.has_value()) ++explicitBonds;
    CHECK(explicitBonds == 1);
    const smiles::ast::Chain& chain = *doc.chain;
    int ringbonds =
        static_cast<int>(suffixes<smiles::ast::RingBond>(*chain.first).size());
    for (const smiles::ast::ChainLink* const link : chain.rest)
      ringbonds +=
          static_cast<int>(suffixes<smiles::ast::RingBond>(*link->atom).size());
    CHECK(ringbonds == 4);
  }

  // mequitazine.smi has one parenthesised branch: `C(C2)`. Confirm the
  // branch survives with its own chain.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_EXAMPLE_DIR) + "/mequitazine.smi");
    const cursiv::ParseResult r =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& doc = *static_cast<const smiles::ast::Smiles*>(r.value);
    const smiles::ast::Chain& chain = *doc.chain;
    bool sawBranch = false;
    if (!suffixes<smiles::ast::Branch>(*chain.first).empty()) sawBranch = true;
    for (const smiles::ast::ChainLink* const link : chain.rest)
      if (!suffixes<smiles::ast::Branch>(*link->atom).empty()) sawBranch = true;
    CHECK(sawBranch);
  }

  // The coverage document: constructs the 12-file corpus never exercises.
  {
    const std::string text =
        cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/coverage.smi");
    REQUIRE(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<smiles::ast::Smiles>();
    REQUIRE(root != nullptr);
    const auto& doc = *root;

    REQUIRE(doc.hasTerminator);

    const Flat flat = flatten(*doc.chain);
    REQUIRE(flat.atoms.size() == 22);

    // [13CH4:1]: isotope, hcount and class on the first atom.
    const smiles::ast::Atom& first = *flat.atoms[0];
    REQUIRE(first.isotope.has_value());
    CHECK(*first.isotope == "13");
    REQUIRE(first.hcount.has_value());
    CHECK(*first.hcount == "H4");
    REQUIRE(first.atomClass.has_value());
    CHECK(*first.atomClass == "1");

    // the `.` between the first atom and the wildcard: Bond::Dot at
    // position 1.
    REQUIRE(flat.bonds[1].has_value());
    CHECK(*flat.bonds[1] == smiles::ast::Bond::Dot);

    // `*` and `[*]`: two wildcard atoms, one plain and one bracketed.
    CHECK(flat.atoms[1]->symbol == "*");
    REQUIRE(!flat.atoms[1]->bracket);
    CHECK(flat.atoms[2]->symbol == "*");
    REQUIRE(flat.atoms[2]->bracket);

    // [Fe+2], [Fe++], [O--]: the three charge spellings.
    REQUIRE(flat.atoms[3]->charge.has_value());
    CHECK(*flat.atoms[3]->charge == "+2");
    REQUIRE(flat.atoms[4]->charge.has_value());
    CHECK(*flat.atoms[4]->charge == "++");
    REQUIRE(flat.atoms[5]->charge.has_value());
    CHECK(*flat.atoms[5]->charge == "--");

    // [se], [as]: aromatic symbols with no organic-subset spelling.
    CHECK(flat.atoms[6]->symbol == "se");
    CHECK(flat.atoms[7]->symbol == "as");

    // C%12C%12: both ring bonds read number 12.
    CHECK(flat.atoms[8]->symbol == "C");
    CHECK(flat.atoms[9]->symbol == "C");
    const smiles::ast::BranchedAtom* ring1 = nullptr;
    const smiles::ast::BranchedAtom* ring2 = nullptr;
    {
      const smiles::ast::Chain& chain = *doc.chain;
      std::vector<const smiles::ast::BranchedAtom*> flatAtoms;
      flatAtoms.push_back(chain.first);
      for (const smiles::ast::ChainLink* const link : chain.rest)
        flatAtoms.push_back(link->atom);
      ring1 = flatAtoms[8];
      ring2 = flatAtoms[9];
    }
    REQUIRE(suffixes<smiles::ast::RingBond>(*ring1).size() == 1);
    CHECK(suffixes<smiles::ast::RingBond>(*ring1)[0]->number == "%12");
    REQUIRE(suffixes<smiles::ast::RingBond>(*ring2).size() == 1);
    CHECK(suffixes<smiles::ast::RingBond>(*ring2)[0]->number == "%12");

    // C$C:C/C=C\C (atoms 10-15, bonds[10] is the implicit link from the
    // ring pair before it): the four bond kinds the earlier checks never
    // used.
    using Bond = smiles::ast::Bond;
    REQUIRE(!flat.bonds[10].has_value());
    REQUIRE(flat.bonds[11].has_value());
    CHECK(*flat.bonds[11] == Bond::Quad);
    REQUIRE(flat.bonds[12].has_value());
    CHECK(*flat.bonds[12] == Bond::Aromatic);
    REQUIRE(flat.bonds[13].has_value());
    CHECK(*flat.bonds[13] == Bond::Up);
    REQUIRE(flat.bonds[14].has_value());
    CHECK(*flat.bonds[14] == Bond::Double);
    REQUIRE(flat.bonds[15].has_value());
    CHECK(*flat.bonds[15] == Bond::Down);

    // The six chirality tags, raw text kept as written.
    const char* const wantChiral[] = {"@@",   "@TH1", "@AL2",
                                      "@SP3", "@TB5", "@OH77"};
    for (int i = 0; i < 6; ++i) {
      const smiles::ast::Atom& atom = *flat.atoms[16 + i];
      REQUIRE(atom.chiral.has_value());
      CHECK(*atom.chiral == wantChiral[i]);
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("smiles_grammar_test");
}
