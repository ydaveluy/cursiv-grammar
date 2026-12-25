#pragma once

#include <string_view>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "typescript/TypeScriptGrammar.hpp"

namespace typescript_template_converter_cases {

inline void run(const cursiv::Parser& parser) {
  namespace ast = typescript::ast;

  for (std::string_view text :
       {"", "text", "'", "``", "`a`", "`a${", "`a${value", "`\\"}) {
    const auto result = typescript::template_open_text(text);
    CHECK(!result && !result.error.empty());
  }
  for (const auto [text, expected] :
       {std::pair<std::string_view, std::string_view>{"`", ""},
        {"`text", "text"},
        {"`$name", "$name"},
        {"`line\nnext", "line\nnext"},
        {"`a\\`b", "a\\`b"},
        {"`a\\${value", "a\\${value"},
        {"`a\\\r\nb", "a\\\r\nb"}}) {
    const auto result = typescript::template_open_text(text);
    CHECK(result && *result.value == expected);
  }
  for (const std::string_view source :
       {"const value = `", "const value = `unterminated;", "const value = `x${",
        "const value = `x\\"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const std::string_view source :
       {"const value=``;", "const value=`a${name}c`;"}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* program = cursiv::ast_cast<ast::Program>(result.value);
    const auto* declaration =
        program && program->body.size() == 1
            ? cursiv::ast_cast<ast::VarDecl>(program->body[0])
            : nullptr;
    const auto* binding = declaration && declaration->declarations.size() == 1
                              ? declaration->declarations[0]
                              : nullptr;
    const auto* value =
        binding ? cursiv::ast_cast<ast::TemplateLit>(binding->init) : nullptr;
    const bool empty = source == "const value=``;";
    const auto* interpolation =
        value && value->expressions.size() == 1
            ? cursiv::ast_cast<ast::Ident>(value->expressions[0])
            : nullptr;
    CHECK(value && value->parent == binding && empty
              ? value->quasis.size() == 1 && value->quasis[0].empty() &&
                    value->expressions.empty()
              : value->quasis.size() == 2 && value->quasis[0] == "a" &&
                    value->quasis[1] == "c" && interpolation &&
                    interpolation->name == "name" &&
                    interpolation->parent == value);
  }
}

}  // namespace typescript_template_converter_cases
