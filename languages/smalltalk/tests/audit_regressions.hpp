#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "smalltalk/ast.hpp"
#include "smalltalk/generated/Smalltalk/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = smalltalk::generated::Smalltalk::createParser();

  namespace ast = smalltalk::ast;
  auto r = cursiv::test::expectCleanParse(*parser, "'can''t'. $z");

  auto* d = as<ast::Sequence>(r.value);
  CHECK(d && d->statements.size() == 2 &&
        as<ast::StringLiteral>(d->statements[0]) &&
        as<ast::StringLiteral>(d->statements[0])->value == "can't" &&
        as<ast::CharLiteral>(d->statements[1]) &&
        as<ast::CharLiteral>(d->statements[1])->value == "z");

  {
    auto result = cursiv::test::expectCleanParse(
        *parser,
        "|| 1e3. -2.5e-2. 16rFF. #(true nil self super). 1 | 2. {1. 2.}. #{'a' "
        "-> 1.}");

    auto* sequence = as<ast::Sequence>(result.value);
    CHECK(sequence && sequence->temps.empty() &&
          sequence->statements.size() == 7);
    if (sequence && sequence->statements.size() == 7) {
      auto* exponent = as<ast::NumberLiteral>(sequence->statements[0]);
      auto* negative = as<ast::NumberLiteral>(sequence->statements[1]);
      auto* hexadecimal = as<ast::NumberLiteral>(sequence->statements[2]);
      auto* literal = as<ast::LiteralArray>(sequence->statements[3]);
      auto* send = as<ast::MessageSend>(sequence->statements[4]);
      auto* array = as<ast::DynamicArray>(sequence->statements[5]);
      auto* dictionary = as<ast::DynamicDictionary>(sequence->statements[6]);
      CHECK(exponent && exponent->value == 1000.0 && negative &&
            negative->value == -0.025 && hexadecimal &&
            hexadecimal->value == 255.0);
      CHECK(literal && literal->items.size() == 4 &&
            as<ast::PseudoVariable>(literal->items[0]) &&
            as<ast::PseudoVariable>(literal->items[1]) &&
            as<ast::SymbolLiteral>(literal->items[2]) &&
            as<ast::SymbolLiteral>(literal->items[2])->name == "self" &&
            as<ast::SymbolLiteral>(literal->items[3]) &&
            as<ast::SymbolLiteral>(literal->items[3])->name == "super");
      CHECK(send && send->selectorParts.size() == 1 &&
            send->selectorParts[0] == "|" && send->args.size() == 1 && array &&
            array->items.size() == 2 && dictionary &&
            dictionary->items.size() == 1);
    }
  }

  for (const auto source : {"[:x]", "[:x :y]"}) {
    const auto result = parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace audit_regressions
