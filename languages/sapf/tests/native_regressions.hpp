#pragma once
#include <cmath>
#include <string_view>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "sapf/ast.hpp"

inline void sapf_native_regressions(const auto& language) {
  namespace ast = sapf::ast;

  // The one item `text` holds, as a `T`.
  const auto only = [&]<class T>(std::string_view text, auto check) {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* file = parsed.template valueAs<ast::File>();
    REQUIRE((file && file->items.size() == 1));
    const auto* item = cursiv::ast_cast<T>(file->items[0]);
    REQUIRE(item);
    CHECK(check(*item));
  };
  // A word that starts like a number and is none is one word.
  for (const std::string_view name :
       {"1/", "2^", "2X", "+/", "-inf", "-exp", "+u", "1ple", "1each", "1e5x",
        "1p", "2pix", "1/2x", "1/2/3", "4c2", "0x1G", "pi2", "pan"})
    only.template operator()<ast::Word>(
        name, [&](const ast::Word& word) { return word.name == name; });
  // A number takes its suffixes and its divisor.
  for (const auto& [text, value] : {std::pair{"0x1F", 31.},
                                    {"4c", .04},
                                    {"4c/2", .02},
                                    {"-1.5e2k", -1.5e5},
                                    {"2pi/20", .3141592653589793},
                                    {"pi", 3.141592653589793},
                                    {".5/.25", 2.},
                                    {"0x", 0.},
                                    {"1e", 1.}})
    only.template operator()<ast::NumberLiteral>(
        text, [&, value = value](const ast::NumberLiteral& number) {
          return std::abs(number.value - value) < 1e-9;
        });

  // Each operators and stack effects.
  const auto words = cursiv::test::expectCleanParse(
      *language.language.parser, "@1 @@ \\a f 1.1 \"d\" [a]");
  const auto* all = words.template valueAs<ast::File>();
  REQUIRE(all);
  REQUIRE(all->items.size() == 3);
  const auto* each = cursiv::ast_cast<ast::EachOp>(all->items[0]);
  const auto* deep = cursiv::ast_cast<ast::EachOp>(all->items[1]);
  CHECK((each && each->marks == "@1" && deep && deep->marks == "@@"));
  const auto* typed = cursiv::ast_cast<ast::FunctionLiteral>(all->items[2]);
  CHECK(typed && typed->params.size() == 2 && typed->params[1]->name == "f" &&
        typed->params[1]->effect == "1.1");

  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser,
      "[] #[] () {} \"hello\" \\x1 [] = f1 { :rate1 2 } +1 1E+2 -3e-2 name2");

  const auto* file = result.template valueAs<ast::File>();
  CHECK(file && file->items.size() == 11);
  REQUIRE(file);
  REQUIRE(file->items.size() == 11);
  const auto* list = cursiv::ast_cast<ast::ListLiteral>(file->items[0]);
  const auto* array = cursiv::ast_cast<ast::ListLiteral>(file->items[1]);
  const auto* group = cursiv::ast_cast<ast::Group>(file->items[2]);
  const auto* form = cursiv::ast_cast<ast::FormLiteral>(file->items[3]);
  const auto* string = cursiv::ast_cast<ast::StringLiteral>(file->items[4]);
  const auto* function = cursiv::ast_cast<ast::FunctionLiteral>(file->items[5]);
  const auto* keyed = cursiv::ast_cast<ast::FormLiteral>(file->items[6]);
  CHECK(list && list->items.empty() && !list->hashPrefix && array &&
        array->items.empty() && array->hashPrefix && group &&
        group->items.empty() && form && form->items.empty());
  CHECK(string && string->value == "hello");
  CHECK(function && function->params.size() == 1 &&
        function->params[0]->name == "x1" && function->body &&
        function->body->items.empty() && function->name &&
        function->name->name == "f1");
  CHECK(keyed && keyed->items.size() == 2 &&
        std::holds_alternative<ast::Key*>(keyed->items[0]) &&
        std::get<ast::Key*>(keyed->items[0])->name == "rate1");
  const auto* one = cursiv::ast_cast<ast::NumberLiteral>(file->items[7]);
  const auto* hundred = cursiv::ast_cast<ast::NumberLiteral>(file->items[8]);
  const auto* small = cursiv::ast_cast<ast::NumberLiteral>(file->items[9]);
  const auto* word = cursiv::ast_cast<ast::Word>(file->items[10]);
  CHECK(one && one->value == 1 && hundred && hundred->value == 100 && small &&
        std::abs(small->value + .03) < 1e-12 && word && word->name == "name2");
  for (const char* source :
       {"[", "{", "(", "\"unterminated", "@23 x", "@@2 x"}) {
    const auto bad = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
}
