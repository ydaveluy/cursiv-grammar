#pragma once

#include <string>
#include <string_view>

#include "abnf/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"

inline void native_regressions(const auto& services) {
  namespace ast = abnf::ast;

  const auto parsed = cursiv::test::expectCleanParse(
      *services.parser,
      "Foo = "
      "123456789012345678901234567890*223456789012345678901234567890%s\"X\"\r\n"
      "fOO =/ %B10.11 / [<prose>]\r\n");

  const auto* root = cursiv::ast_cast<ast::Rulelist>(parsed.value);
  CHECK(root && root->rules.size() == 2);
  if (root && root->rules.size() == 2) {
    const auto* first = root->rules[0];
    CHECK(first->name == "Foo" && !first->incremental && first->parent == root);
    const auto* second = root->rules[1];
    CHECK(second->name == "fOO" && second->incremental &&
          second->parent == root &&
          second->elements->concatenations.size() == 2);
    const auto* repetition = first->elements->concatenations[0]->repetitions[0];
    CHECK(repetition->hasStar && !repetition->exact &&
          repetition->min == "123456789012345678901234567890" &&
          repetition->max == "223456789012345678901234567890");
    const auto* text = cursiv::ast_cast<ast::CharVal>(repetition->element);
    CHECK(text && text->text == "%s\"X\"" && text->parent == repetition);
    const auto* number = cursiv::ast_cast<ast::NumVal>(
        second->elements->concatenations[0]->repetitions[0]->element);
    CHECK(number && number->text == "%B10.11");
    const auto* option = cursiv::ast_cast<ast::OptionElem>(
        second->elements->concatenations[1]->repetitions[0]->element);
    const auto* prose =
        option ? cursiv::ast_cast<ast::ProseVal>(
                     option->alt->concatenations[0]->repetitions[0]->element)
               : nullptr;
    CHECK(prose && prose->text == "<prose>");
  }
  struct Case {
    const char* text;
    const char* message;
  };
  for (const auto& c : {Case{"a = 3*2\"x\"\r\n", "repetition maximum"},
                        {"a = %b2\r\n", "outside its base"},
                        {"a = %dA\r\n", "outside its base"},
                        {"a = %x41-42.43\r\n", "two bounds"},
                        {"a = %x41-42-43\r\n", "two bounds"},
                        {"some_name = \"a\"\r\n", "rule name"},
                        {"a = some_name\r\n", "rule name"},
                        {"a = \"é\"\r\n", "printable ASCII"},
                        {"a = \"a\tb\"\r\n", "printable ASCII"},
                        {"a = <é>\r\n", "printable ASCII"},
                        {"a = \"x\"\"y\"\r\n", "Separate concatenated"},
                        {"a = \"x\"\r\n/ \"y\"\r\n", "must be indented"},
                        {"a = 2 \"x\"\r\n", "attached"},
                        {"a = 1 *2\"x\"\r\n", "attached"},
                        {"a = \"x\" b = \"y\"\r\n", "new line"}}) {
    cursiv::test::expectCleanParse(*services.parser, c.text, c.text);

    const auto checked = cursiv::test::validationHelper(services, c.text);
    CHECK(checked.diagnostics.size() == 1 &&
          checked.diagnostics[0].message.find(c.message) != std::string::npos);
  }
  for (std::string text :
       {"a\r\n =\r\n (\r\n  \"x\"\r\n )\r\n",
        "a = \"x\" ; comment\r\n  \"y\"\r\n", "a = \"x\"\r\n / \"y\"\r\n",
        "a = %xFF-00\r\n", "a = \"\" <>\r\n",
        "a = 123456789012345678901234567890\"x\"\r\n"})
    CHECK(cursiv::test::validationHelper(services, text).diagnostics.empty());
  for (std::string_view text : {"a\r\n= \"x\"\r\n", "a =\r\n\"x\"\r\n",
                                "a = (\r\n\"x\")\r\n", "a = [\"x\"\r\n]\r\n"}) {
    const auto checked =
        cursiv::test::validationHelper(services, std::string(text));
    CHECK(!checked.diagnostics.empty());
  }
  const std::string bad = "a = 3*2\"x\"\r\n";
  const auto precise = cursiv::test::validationHelper(services, bad);
  CHECK(precise.diagnostics.size() == 1 &&
        precise.diagnostics[0].range.begin == bad.find('2') &&
        precise.diagnostics[0].range.end == bad.find('2') + 1);
}
