#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "stringtemplate/ast.hpp"
#include "stringtemplate/generated/Stringtemplate/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = stringtemplate::generated::Stringtemplate::createParser();

  namespace ast = stringtemplate::ast;
  auto r = cursiv::test::expectCleanParse(*parser, "  hello < name > world\n");

  auto* t = as<ast::Template>(r.value);
  CHECK(t && t->elements.size() == 3 && as<ast::Text>(t->elements[0]) &&
        as<ast::Text>(t->elements[0])->value == "  hello " &&
        as<ast::Text>(t->elements[2]) &&
        as<ast::Text>(t->elements[2])->value == " world\n");
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser, "<\\n><\\t><\\ ><\\u0041><\"a\nb\"><true><false>");

    const auto* root = as<ast::Template>(result.value);
    CHECK(root && root->elements.size() == 7);
    if (root && root->elements.size() == 7) {
      const char* expected[] = {"\n", "\t", " ", "A"};
      for (std::size_t i = 0; i < 4; ++i) {
        const auto* text = as<ast::Text>(root->elements[i]);
        CHECK(text && text->value == expected[i]);
      }
      const auto* tag = as<ast::ExprTag>(root->elements[4]);
      const auto* map = tag ? as<ast::MapExpr>(tag->value) : nullptr;
      const auto* string = map && map->sources.size() == 1
                               ? as<ast::StringExpr>(map->sources[0])
                               : nullptr;
      CHECK(string && string->value == "a\nb");
    }
  }
  {
    const auto result =
        cursiv::test::expectCleanParse(*parser, R"(\\<\n>\<tail\)");
    const auto* root = as<ast::Template>(result.value);
    CHECK(root && root->elements.size() == 3);
    if (root && root->elements.size() == 3) {
      const char* expected[] = {"\\", "\n", "<tail\\"};
      for (std::size_t i = 0; i < 3; ++i) {
        const auto* text = as<ast::Text>(root->elements[i]);
        CHECK(text && text->value == expected[i]);
      }
    }
  }
  for (const auto source : {"<\\u41>", "<\\u>", "<\\b>", "<\\r>", "<\\z>",
                            "<é>", "<if>", "<super>"}) {
    const auto result = parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace audit_regressions
