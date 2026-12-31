#pragma once

#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "lark/ast.hpp"

inline void native_regressions(const auto& services) {
  namespace ast = lark::ast;

  const char* source = R"lark(# grammar
!?start{item}.123456789012345678901234567890: item \
    "\u0061"
 # alternative
 | ["b"]~٢..٤ -> choice
%import .foo.bar (A, b)
%declare X Y
)lark";
  const auto parsed = cursiv::test::expectCleanParse(*services.parser, source);

  const auto* root = cursiv::ast_cast<ast::Start>(parsed.value);
  CHECK(root && root->items.size() == 3);
  if (root && root->items.size() == 3) {
    const auto* d = cursiv::ast_cast<ast::Declaration>(root->items[0]);
    CHECK(d && d->name == "start" && d->modifiers == "!?" && !d->terminal &&
          d->params.size() == 1 && d->params[0]->name == "item" &&
          d->priority == "123456789012345678901234567890");
    CHECK(d && d->body && d->body->alternatives.size() == 2);
    if (d && d->body && d->body->alternatives.size() == 2) {
      const auto* first = d->body->alternatives[0]->expansion;
      CHECK(first && first->items.size() == 2);
      if (first && first->items.size() == 2) {
        const auto* value =
            std::get_if<ast::Value*>(&first->items[1]->atom->content);
        const auto* literal =
            value ? cursiv::ast_cast<ast::Literal>(*value) : nullptr;
        CHECK(literal && literal->text == R"("\u0061")");
      }
      const auto* second = d->body->alternatives[1];
      CHECK(second->label == "choice" && second->expansion->items.size() == 1);
      if (second->expansion->items.size() == 1) {
        const auto* e = second->expansion->items[0];
        CHECK(e->atom->maybe && e->repeatMin == "٢" && e->repeatMax == "٤");
      }
    }
    const auto* import = cursiv::ast_cast<ast::ImportStmt>(root->items[1]);
    CHECK(import && import->relative && import->path.size() == 2 &&
          import->path[0] == "foo" && import->path[1] == "bar" &&
          import->names.size() == 2 && import->names[0]->name == "A" &&
          import->names[1]->name == "b");
    const auto* declared = cursiv::ast_cast<ast::DeclareStmt>(root->items[2]);
    CHECK(declared && declared->names.size() == 2 &&
          declared->names[0]->name == "X" && declared->names[1]->name == "Y");
  }
  struct RuntimeCase {
    const char* text;
    const char* message;
  };
  for (const auto& c : {RuntimeCase{"start{x,x}: x\n", "repeated"},
                        {"?_start: \"x\"\n", "question mark"},
                        {"start: \"x\"~4..2\n", "upper bound"},
                        {"start: \"x\"~-2..2\n", "negative lower"},
                        {"start: \"x\"~٢..١\n", "upper bound"},
                        {"start: \"\"\n", "empty terminal"},
                        {"start: /a\nb/\n", "x flag"},
                        {"A{item}: item\n", "template parameters"},
                        {"start: A{\"x\"}\nA: \"a\"\n", "template must"},
                        {"start: \"x\" -> A\n", "alias must"},
                        {"!!start: \"x\"\n", "only once"},
                        {"!A: \"x\"\n", "Only rules"},
                        {"start{A}: A\n", "parameter must"}}) {
    cursiv::test::expectCleanParse(*services.parser, c.text, c.text);

    const auto result = cursiv::test::validationHelper(services, c.text);
    CHECK(result.diagnostics.size() == 1 &&
          result.diagnostics[0].message.find(c.message) != std::string::npos);
  }
  for (std::string text : {"start: /a\nb/x\n", "start: \"x\"~٠..٢\n",
                           "start.99999999999999999999999999999999: \"x\"\n"})
    CHECK(cursiv::test::validationHelper(services, text).diagnostics.empty());
  const auto adjacent = services.parser->parse(
      "start: \"x\"?_item\n_item: \"y\"\n", cursiv::kNoCancel);
  CHECK(!adjacent.accepted || adjacent.cst().recovered() ||
        !adjacent.diagnostics.empty());
  cursiv::test::expectCleanParse(*services.parser,
                                 "start: \"x\"? _item\n_item: \"y\"\n");

  const std::string text = "start: \"x\"~4..2\n";
  const auto precise = cursiv::test::validationHelper(services, text);
  CHECK(precise.diagnostics.size() == 1 &&
        precise.diagnostics[0].range.begin == text.find('2') &&
        precise.diagnostics[0].range.end == text.find('2') + 1);
}
