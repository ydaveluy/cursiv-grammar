#pragma once

#include "cursiv/Check.hpp"
#include "interpolation_cases.hpp"

namespace v_interpolation_targeted {
namespace ast = v::ast;

// Additional exact V 0.4.12 parser-only sources, frozen 2026-11-01:
// native-targeted-results06 and native-extra-results07. Old 46 cases unchanged.
struct Case {
  const char* name;
  std::string_view source;
  bool accepted;
  const cursiv::AstTypeTag* expressionType;
  std::string_view tail;
};
inline const Case cases[] = {
    {"short-call-call-tail", R"VCASE(fn main(){s:='$f()()'}
)VCASE",
     true, &cursiv::kAstTypeTag<ast::CallExpr>, R"VCASE(())VCASE"},
    {"short-method-call-call-tail", R"VCASE(fn main(){s:='$f().g()()'}
)VCASE",
     true, &cursiv::kAstTypeTag<ast::CallExpr>, R"VCASE(())VCASE"},
    {"short-call-selector-continuation", R"VCASE(fn main(){s:='$f().g().h'}
)VCASE",
     true, &cursiv::kAstTypeTag<ast::SelectorExpr>, R"VCASE()VCASE"},
    {"unsafe-empty-expression-body", R"VCASE(fn main(){s:='${unsafe {}}'}
)VCASE",
     false, nullptr, R"VCASE()VCASE"},
    {"unsafe-multiple-expression-body", R"VCASE(fn main(){s:='${unsafe {1;2}}'}
)VCASE",
     false, nullptr, R"VCASE()VCASE"},
    {"unsafe-single-expression-control", R"VCASE(fn main(){s:='${unsafe {1}}'}
)VCASE",
     true, &cursiv::kAstTypeTag<ast::UnsafeExpr>, R"VCASE()VCASE"},
    {"unsafe-call-expression-control", R"VCASE(fn main(){s:='${unsafe {f()}}'}
)VCASE",
     true, &cursiv::kAstTypeTag<ast::UnsafeExpr>, R"VCASE()VCASE"},
    {"short-call-name-argument", R"VCASE(fn main(){s:='$f(x)'}
)VCASE",
     false, nullptr, R"VCASE()VCASE"},
    {"short-call-bool-argument", R"VCASE(fn main(){s:='$f(true)'}
)VCASE",
     true, &cursiv::kAstTypeTag<ast::CallExpr>, R"VCASE()VCASE"},
    {"short-call-parenthesized-argument", R"VCASE(fn main(){s:='$f((1))'}
)VCASE",
     false, nullptr, R"VCASE()VCASE"},
    {"short-call-string-argument", R"VCASE(fn main(){s:="$f('x')"}
)VCASE",
     false, nullptr, R"VCASE()VCASE"},
    {"unsafe-nested-expression-body",
     R"VCASE(fn main(){s:='${unsafe {unsafe {1}}}'}
)VCASE",
     false, nullptr, R"VCASE()VCASE"},
};

template <class Language>
void run(const Language& language) {
  for (const auto& c : cases) {
    const std::string source(c.source);
    const auto parsed = language.parser->parse(source, cursiv::kNoCancel);
    const auto validation = cursiv::test::validationHelper(language, source);
    const bool clean = parsed.accepted && !parsed.cst().recovered() &&
                       parsed.diagnostics.empty();
    CHECK((clean && validation.diagnostics.empty()) == c.accepted);
    if (!c.accepted || !clean) continue;
    CHECK(v_interpolation::tree(language, parsed));
    CHECK(validation.document &&
          v_interpolation::tree(language, validation.document->parseResult,
                                validation.document.get()));
    const auto* text = cursiv::ast_cast<ast::InterpolatedString>(
        v_interpolation::value(parsed));
    CHECK(text && text->texts.size() == 2 && text->interpolations.size() == 1);
    if (!text || text->texts.size() != 2 || text->interpolations.size() != 1)
      continue;
    CHECK(text->texts[0].empty() && text->texts[1] == c.tail);
    const auto literal = c.source.substr(
        std::string_view("fn main(){s:=").size(),
        c.source.size() - std::string_view("fn main(){s:=").size() - 2);
    CHECK(parsed.cst().text(text->cstNodeId) == literal);
    const auto* hole = text->interpolations[0];
    const auto* expression = hole ? hole->expression : nullptr;
    CHECK(expression && expression->type == c.expressionType);
    if (!expression) continue;
    const auto spelling = [&](const cursiv::AstNode* node) -> std::string_view {
      return node && node->cstNodeId != cursiv::kNoNode
                 ? parsed.cst().text(node->cstNodeId)
                 : std::string_view{};
    };
    if (std::string_view(c.name) == "short-call-call-tail") {
      const auto* call = cursiv::ast_cast<ast::CallExpr>(expression);
      const auto* callee =
          call ? cursiv::ast_cast<ast::Ident>(call->callee) : nullptr;
      CHECK(call && call->args.empty() && callee && callee->name == "f");
      CHECK(spelling(callee) == "f" && spelling(call) == "f()");
    }
    if (std::string_view(c.name) == "short-method-call-call-tail" ||
        std::string_view(c.name) == "short-call-selector-continuation") {
      const auto* outerField = cursiv::ast_cast<ast::SelectorExpr>(expression);
      const auto* method = cursiv::ast_cast<ast::CallExpr>(
          outerField ? outerField->object : expression);
      const auto* field =
          method ? cursiv::ast_cast<ast::SelectorExpr>(method->callee)
                 : nullptr;
      const auto* call =
          field ? cursiv::ast_cast<ast::CallExpr>(field->object) : nullptr;
      const auto* callee =
          call ? cursiv::ast_cast<ast::Ident>(call->callee) : nullptr;
      CHECK(method && method->args.empty() && field && field->field == "g" &&
            call && call->args.empty() && callee && callee->name == "f" &&
            (std::string_view(c.name) != "short-call-selector-continuation" ||
             (outerField && outerField->field == "h")));
      CHECK(spelling(callee) == "f" && spelling(call) == "f()");
      CHECK(spelling(field) == "f().g");
      CHECK(spelling(method) == "f().g()");
      if (std::string_view(c.name) == "short-call-selector-continuation")
        CHECK(spelling(outerField) == "f().g().h");
    }
    if (std::string_view(c.name) == "short-call-bool-argument") {
      const auto* call = cursiv::ast_cast<ast::CallExpr>(expression);
      const auto* argument = call && call->args.size() == 1
                                 ? cursiv::ast_cast<ast::BoolLit>(call->args[0])
                                 : nullptr;
      CHECK(argument && argument->value);
    }
    if (c.expressionType == &cursiv::kAstTypeTag<ast::UnsafeExpr>) {
      const cursiv::AstNode* value = nullptr;
      std::size_t children = 0;
      language.astReflection->visitProperties(
          *expression,
          [&](std::string_view member, std::uint32_t, cursiv::AstNode& child) {
            ++children;
            if (member == "value") value = &child;
          });
      CHECK(children == 1 && value &&
            language.astReflection->isInstance(
                *value, &cursiv::kAstTypeTag<ast::Expr>));
      if (std::string_view(c.name) == "unsafe-single-expression-control") {
        const auto* number = cursiv::ast_cast<ast::IntLit>(value);
        CHECK(number && number->text == "1");
      } else {
        const auto* call = cursiv::ast_cast<ast::CallExpr>(value);
        const auto* callee =
            call ? cursiv::ast_cast<ast::Ident>(call->callee) : nullptr;
        CHECK(call && call->args.empty() && callee && callee->name == "f");
      }
    }
  }
}
}  // namespace v_interpolation_targeted
