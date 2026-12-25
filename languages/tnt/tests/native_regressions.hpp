#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "tnt/CoreServices.hpp"
#include "tnt/ast.hpp"

namespace native_regressions {
inline void run() {
  auto language =
      cursiv::createLanguage<tnt::TntCoreServices, tnt::TntSharedCoreServices,
                             tnt::install_core_module>();

  namespace ast = tnt::ast;
  const std::string source = "~Aa:S(a+b)=SSa";
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* negated = cursiv::ast_cast<ast::Negation>(result.value);
  const auto* quantified =
      negated ? cursiv::ast_cast<ast::QuantifiedExpression>(negated->expression)
              : nullptr;
  const auto* equation =
      quantified ? cursiv::ast_cast<ast::Equation>(quantified->expression)
                 : nullptr;
  const auto* successor =
      equation ? cursiv::ast_cast<ast::SuccessorExpression>(equation->left)
               : nullptr;

  CHECK(negated && negated->count == 1 && quantified && quantified->variable &&
        quantified->variable->letter == "a" && equation);
  CHECK(successor && successor->count == 1 &&
        cursiv::ast_cast<ast::GroupedExpression>(successor->expression));
  for (const char* text :
       {"∀a′:!<Sa′=0∨Ea:a=0>", "~!~a=b", "<a=a∧b=b>", "<a=a⊃b=b>", "<a=a→b=b>",
        "<a=a]b=b>", "(a⋅b)=(a.b)", "SS(Sa+SSb)=SS(a*b)"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
  }
  const auto primes =
      cursiv::test::expectCleanParse(*language.language.parser, "a ′ ' = a");
  const auto* primeEquation = cursiv::ast_cast<ast::Equation>(primes.value);
  const auto* variable =
      primeEquation ? cursiv::ast_cast<ast::Variable>(primeEquation->left)
                    : nullptr;
  CHECK(variable && variable->primes == 2);
  for (const auto& [text, code] :
       {std::pair{"f=f", "tnt.variable"}, std::pair{"a+b*c=a", "tnt.term"},
        std::pair{"(a)=a", "tnt.term"},
        std::pair{"<a=a&Aa:a=a>", "tnt.binding"},
        std::pair{"<S(a+b)=c&Aa:a=a>", "tnt.binding"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto validation =
        cursiv::test::validationHelper(language.language, text);
    bool found = false;
    for (const auto& d : validation.diagnostics)
      if (d.code && d.code->isString() && d.code->string() == code)
        found = true;
    CHECK(found);
  }
}
}  // namespace native_regressions
