#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "smiles/CoreServices.hpp"
#include "smiles/ast.hpp"
#include "smiles/generated/Smiles/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = smiles::generated::Smiles::createParser();

  namespace ast = smiles::ast;
  cursiv::test::expectCleanParse(*parser, "C\t");

  const auto language = cursiv::createLanguage<smiles::SmilesCoreServices,
                                               smiles::SmilesSharedCoreServices,
                                               smiles::install_core_module>();
  for (const char* symbol :
       {"Nh", "Mc", "Ts", "Og", "Uut", "b", "si", "te", "#6", "'Rf'", "'Og'"}) {
    const std::string text = "[" + std::string(symbol) + "]";
    auto parsed = cursiv::test::expectCleanParse(*parser, text);
    auto* root = as<ast::Smiles>(parsed.value);
    CHECK(root && root->chain && root->chain->first->atom->symbol == symbol);
    CHECK(cursiv::test::validationHelper(language.language, text)
              .diagnostics.empty());
  }
  for (const char* text :
       {"", " C  ", "C(C)1CC1", "C%(12345)CC%(12345)", "N->[Cu]", "[Cu]<-N",
        "C~C", "[CH12+0]", "[C-0]", "N[C@ TH1](C)(O)F", "C/1CC\\1"}) {
    cursiv::test::expectCleanParse(*parser, text, text);

    CHECK(cursiv::test::validationHelper(language.language, text)
              .diagnostics.empty());
  }
  {
    const auto parsed = parser->parse("C(C)1CC1", cursiv::kNoCancel);
    const auto* root = as<ast::Smiles>(parsed.value);
    const auto* first = root && root->chain ? root->chain->first : nullptr;
    CHECK(first && first->suffixes.size() == 2 &&
          cursiv::ast_cast<ast::Branch>(first->suffixes[0]) &&
          cursiv::ast_cast<ast::RingBond>(first->suffixes[1]));
  }
  {
    const auto parsed = parser->parse("[13CH12+0:42]", cursiv::kNoCancel);
    const auto* root = as<ast::Smiles>(parsed.value);
    const auto* atom = root && root->chain ? root->chain->first->atom : nullptr;
    CHECK(atom && atom->isotope && *atom->isotope == "13" && atom->hcount &&
          *atom->hcount == "H12" && atom->charge && *atom->charge == "+0" &&
          atom->atomClass && *atom->atomClass == "42");
  }
  struct Invalid {
    std::string text;
    std::string_view code;
    std::string_view span;
  };
  for (const auto& item :
       {Invalid{"[Xx]", "smiles.symbol", "Xx"},
        Invalid{"['C']", "smiles.symbol", "'C'"},
        Invalid{"['Lr']", "smiles.symbol", "'Lr'"},
        Invalid{"['Uuo']", "smiles.symbol", "'Uuo'"},
        Invalid{"[65536C]", "smiles.isotope", "65536"},
        Invalid{"[CH256]", "smiles.hcount", "H256"},
        Invalid{"[C+1000]", "smiles.charge", "+1000"},
        Invalid{"[C:2147483648]", "smiles.atomClass", "2147483648"},
        Invalid{"[C@SP4]", "smiles.chiral", "@SP4"},
        Invalid{"C%(123456)", "smiles.ringNumber", "%(123456)"},
        Invalid{"C1", "smiles.ringUnclosed", "1"},
        Invalid{"C11", "smiles.ringSelf", "1"},
        Invalid{"C1C1", "smiles.ringDuplicate", "1"},
        Invalid{"[C+++]", "smiles.charge", "+++"}}) {
    cursiv::test::expectCleanParse(*parser, item.text, item.text);

    const auto validation =
        cursiv::test::validationHelper(language.language, item.text);
    bool found = false;
    for (const auto& diagnostic : validation.diagnostics) {
      if (diagnostic.code && diagnostic.code->isString() &&
          diagnostic.code->string() == item.code &&
          std::string_view(item.text).substr(
              diagnostic.range.begin,
              diagnostic.range.end - diagnostic.range.begin) == item.span)
        found = true;
    }
    CHECK(found);
  }
}
}  // namespace audit_regressions
