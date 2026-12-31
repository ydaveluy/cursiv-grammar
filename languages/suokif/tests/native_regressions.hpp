#pragma once

#include <string>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "suokif/CoreServices.hpp"
#include "suokif/ast.hpp"

namespace native_regressions {
inline void run() {
  auto language = cursiv::createLanguage<suokif::SuokifCoreServices,
                                         suokif::SuokifSharedCoreServices,
                                         suokif::install_core_module>();
  namespace ast = suokif::ast;

  const std::string source = R"((forall (?1 @_) (xor (P ?1) (Q @_))))";
  const auto parsed =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* doc = cursiv::ast_cast<ast::Document>(parsed.value);
  const auto* quantifier = doc && doc->sentences.size() == 1
                               ? cursiv::ast_cast<ast::List>(doc->sentences[0])
                               : nullptr;
  const auto* binder = quantifier && quantifier->items.size() == 3
                           ? cursiv::ast_cast<ast::List>(quantifier->items[1])
                           : nullptr;
  const auto* body = quantifier && quantifier->items.size() == 3
                         ? cursiv::ast_cast<ast::List>(quantifier->items[2])
                         : nullptr;
  const auto* first = binder && binder->items.size() == 2
                          ? cursiv::ast_cast<ast::Variable>(binder->items[0])
                          : nullptr;
  const auto* second = binder && binder->items.size() == 2
                           ? cursiv::ast_cast<ast::Variable>(binder->items[1])
                           : nullptr;
  const auto* connective = body && body->items.size() == 3
                               ? cursiv::ast_cast<ast::Word>(body->items[0])
                               : nullptr;

  CHECK(first && first->name == "?1" && second && second->name == "@_");
  CHECK(connective && connective->name == "xor" && body->parent == quantifier &&
        binder->parent == quantifier);

  const auto values = cursiv::test::expectCleanParse(
      *language.language.parser,
      R"((P 9007199254740993 1,25 -12e-300 "a  \\b λ" FooFn (FooFn A)))");
  const auto* valueDoc = cursiv::ast_cast<ast::Document>(values.value);
  const auto* relation =
      valueDoc && valueDoc->sentences.size() == 1
          ? cursiv::ast_cast<ast::List>(valueDoc->sentences[0])
          : nullptr;
  CHECK(relation && relation->items.size() == 7);
  if (relation && relation->items.size() == 7) {
    const auto* integer = cursiv::ast_cast<ast::Number>(relation->items[1]);
    const auto* decimal = cursiv::ast_cast<ast::Number>(relation->items[2]);
    const auto* exponent = cursiv::ast_cast<ast::Number>(relation->items[3]);
    const auto* string = cursiv::ast_cast<ast::Str>(relation->items[4]);
    CHECK(integer && integer->value == "9007199254740993" && decimal &&
          decimal->value == "1,25" && exponent &&
          exponent->value == "-12e-300");
    CHECK(string && string->literal == R"("a  \\b λ")");
    CHECK(cursiv::ast_cast<ast::Word>(relation->items[5]) &&
          cursiv::ast_cast<ast::List>(relation->items[6]));
  }
  for (const char* text :
       {source.c_str(), "(equal (FooFn A) 1e99999999999999999999)",
        "(equal (price SingleTicket Adult) (MeasureFn 1.90 EuroDollar))",
        "(equal (P A) (Q B))", "(?pred @args)", "(P 1abc)",
        "(P \"line\nnext\")"}) {
    const auto validation =
        cursiv::test::validationHelper(language.language, text);
    CHECK(validation.diagnostics.empty());
  }
  for (const auto& [text, code] :
       {std::pair{"(not (P A) (Q B))", "suokif.arguments"},
        std::pair{"(forall () (P A))", "suokif.arguments"},
        std::pair{"(forall (A) (P A))", "suokif.variable"},
        std::pair{"(P and)", "suokif.term"},
        std::pair{"(equal A and)", "suokif.term"},
        std::pair{"(equal (not A) B)", "suokif.sentence"},
        std::pair{"(equal A B C)", "suokif.arguments"},
        std::pair{"(FooFn A)", "suokif.sentence"},
        std::pair{"Atom", "suokif.sentence"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto validation =
        cursiv::test::validationHelper(language.language, text);
    bool found = false;
    for (const auto& diagnostic : validation.diagnostics) {
      if (diagnostic.code && diagnostic.code->isString() &&
          diagnostic.code->string() == code)
        found = true;
    }
    CHECK(found);
  }
  const auto legacy =
      cursiv::test::validationHelper(language.language, "(= A B)");
  CHECK(legacy.diagnostics.size() == 1 && legacy.diagnostics[0].code &&
        legacy.diagnostics[0].code->isString() &&
        legacy.diagnostics[0].code->string() == "suokif.equality");
}
}  // namespace native_regressions
