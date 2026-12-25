#pragma once
#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "ruleworks/ast.hpp"
namespace native_followup {
namespace ast = ruleworks::ast;
template <class T>
const T* as(const cursiv::AstNode* node) {
  return node && node->type == &cursiv::kAstTypeTag<T>
             ? static_cast<const T*>(node)
             : nullptr;
}
inline void run(const auto& services) {
  const std::string source = R"((entry-block main)
(on-entry (write 42. +7. |a||b| (- <n>))
          (trace on wm)
          (sql-fetch-as-object '<column>'))
(end-block main))";
  const auto result =
      cursiv::test::expectCleanParse(*services.language.parser, source);

  const auto* program = result.template valueAs<ast::Program>();
  const ast::OnEntry* entry = nullptr;
  if (program && program->constructs.size() == 3 &&
      program->constructs[1]->lines.size() == 1) {
    if (const auto* item =
            std::get_if<ast::OnEntry*>(&program->constructs[1]->lines[0]))
      entry = *item;
  }
  CHECK(entry && entry->actions.size() == 3);
  if (entry && entry->actions.size() == 3) {
    const auto* write = as<ast::Action>(entry->actions[0]);
    CHECK(write && write->kind == ast::ActionKind::write &&
          write->values.size() == 4);
    if (write && write->values.size() == 4) {
      const auto* first = as<ast::Literal>(write->values[0]);
      const auto* second = as<ast::Literal>(write->values[1]);
      const auto* quoted = as<ast::Literal>(write->values[2]);
      const auto* unary = as<ast::ArithExpr>(write->values[3]);
      CHECK(first && std::get_if<std::int64_t>(&first->value) &&
            *std::get_if<std::int64_t>(&first->value) == 42 && second &&
            std::get_if<std::int64_t>(&second->value) &&
            *std::get_if<std::int64_t>(&second->value) == 7);
      CHECK(quoted && std::get_if<std::string>(&quoted->value) &&
            *std::get_if<std::string>(&quoted->value) == "a|b");
      CHECK(unary && unary->op == ast::ArithOp::sub && !unary->left &&
            as<ast::Variable>(unary->right) &&
            as<ast::Variable>(unary->right)->name == "n");
    }
    const auto* trace = as<ast::Action>(entry->actions[1]);
    const auto* option = trace && trace->values.size() == 1
                             ? as<ast::Literal>(trace->values[0])
                             : nullptr;
    CHECK(trace && trace->kind == ast::ActionKind::trace && option &&
          std::get_if<std::string_view>(&option->value) &&
          *std::get_if<std::string_view>(&option->value) == "wm");
    const auto* sql = as<ast::Action>(entry->actions[2]);
    const auto* variable = sql && sql->values.size() == 1
                               ? as<ast::QuotedVariable>(sql->values[0])
                               : nullptr;
    CHECK(sql && sql->kind == ast::ActionKind::sql_fetch_as_object &&
          variable && variable->name == "column");
  }
  {
    const auto method = cursiv::test::expectCleanParse(
        *services.language.parser,
        "(method f (accepts <self> when instance of base <other> instance of "
        "child) "
        "(returns <result> instance of result-class))");

    const auto* root = method.template valueAs<ast::Program>();
    const ast::MethodDecl* declaration = nullptr;
    if (root && root->constructs.size() == 1 &&
        root->constructs[0]->lines.size() == 1) {
      if (const auto* item =
              std::get_if<ast::MethodDecl*>(&root->constructs[0]->lines[0]))
        declaration = *item;
    }
    CHECK(declaration && declaration->params.size() == 1 &&
          declaration->params[0]->domainClass == "child" &&
          declaration->returns &&
          declaration->returns->domainClass == "result-class");
  }
  for (const auto text :
       {"(rule r (base ^id <id> --> (widget ^count <id>) --> (write <id>))",
        "(declaration-block a end-block a)", "(on-entry (trace on tm))",
        "(on-entry (write |a\nb|))"}) {
    const auto invalid =
        services.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
}
}  // namespace native_followup
