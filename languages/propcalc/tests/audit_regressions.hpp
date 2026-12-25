#pragma once

#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "propcalc/CoreServices.hpp"
#include "propcalc/ast.hpp"

namespace audit_regressions {
inline void run() {
  namespace ast = propcalc::ast;
  const auto language =
      cursiv::createLanguage<propcalc::PropcalcCoreServices,
                             propcalc::PropcalcSharedCoreServices,
                             propcalc::install_core_module>();

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, "p v q ^ r -> s <-> t |- p");
    const auto* root = cursiv::ast_cast<ast::Proposition>(parsed.value);
    const auto* iff =
        root ? cursiv::ast_cast<ast::Binary>(root->premises) : nullptr;
    const auto* implication =
        iff ? cursiv::ast_cast<ast::Binary>(iff->left) : nullptr;
    const auto* disjunction =
        implication ? cursiv::ast_cast<ast::Binary>(implication->left)
                    : nullptr;
    const auto* conjunction =
        disjunction ? cursiv::ast_cast<ast::Binary>(disjunction->right)
                    : nullptr;
    CHECK(iff && iff->op == ast::Connective::equivalence && implication &&
          implication->op == ast::Connective::implication && disjunction &&
          disjunction->op == ast::Connective::disjunction && conjunction &&
          conjunction->op == ast::Connective::conjunction);
  }
  {
    const auto parsed =
        language.language.parser->parse("p -> q -> r |- p", cursiv::kNoCancel);
    const auto* root = cursiv::ast_cast<ast::Proposition>(parsed.value);
    const auto* outer =
        root ? cursiv::ast_cast<ast::Binary>(root->premises) : nullptr;
    const auto* inner =
        outer ? cursiv::ast_cast<ast::Binary>(outer->left) : nullptr;
    CHECK(outer && inner && outer->op == ast::Connective::implication &&
          inner->op == ast::Connective::implication);
  }
  for (const std::string text :
       {"|-", "! |- p", "p ^ |- q", "p -> |- q", "() |- p"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto validation =
        cursiv::test::validationHelper(language.language, text);
    bool found = false;
    for (const auto& diagnostic : validation.diagnostics) {
      if (diagnostic.code && diagnostic.code->isString() &&
          diagnostic.code->string() == "propcalc.operand")
        found = true;
    }
    CHECK(found);
  }
  {
    const std::string text = "p q |- p";
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* root = cursiv::ast_cast<ast::Proposition>(parsed.value);
    const auto* variable =
        root ? cursiv::ast_cast<ast::VariableRef>(root->premises) : nullptr;
    CHECK(variable && variable->name == "p" &&
          variable->extraNames.size() == 1 && variable->extraNames[0] == "q");
    const auto validation =
        cursiv::test::validationHelper(language.language, text);
    CHECK(validation.diagnostics.size() == 1 &&
          validation.diagnostics[0].code &&
          validation.diagnostics[0].code->isString() &&
          validation.diagnostics[0].code->string() == "propcalc.operator" &&
          validation.diagnostics[0].range.begin == 2 &&
          validation.diagnostics[0].range.end == 3);
  }
}
}  // namespace audit_regressions
