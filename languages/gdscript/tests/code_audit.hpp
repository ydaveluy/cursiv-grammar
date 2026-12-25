#pragma once

#include <functional>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "gdscript/CoreServices.hpp"
#include "gdscript/ast.hpp"

namespace code_audit {
namespace ast = gdscript::ast;
inline void run() {
  const auto language =
      cursiv::createLanguage<gdscript::GdscriptCoreServices,
                             gdscript::GdscriptSharedCoreServices,
                             gdscript::install_core_module>();

  auto parse = [&](std::string_view source) {
    auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    CHECK(result.valueAs<ast::Program>() != nullptr);
    std::unordered_set<const cursiv::AstNode*> reached;
    std::function<void(const cursiv::AstNode*, const cursiv::AstNode*)> visit =
        [&](const auto* n, const auto* parent) {
          if (!n) return;
          CHECK(n->parent == parent);
          if (!reached.insert(n).second) {
            CHECK(!"unique ownership");
            return;
          }
          language.language.astReflection->visitProperties(
              *n, [&](auto, auto, auto& child) { visit(&child, n); });
        };
    visit(result.value, nullptr);
    CHECK(reached.size() == result.nodes().size());
    return result;
  };
  auto validate = [&](std::string_view source) {
    cursiv::Document document(cursiv::TextDocument::create(
        "memory:gdscript", "gdscript", 0, std::string(source)));
    document.language = &language.language;
    document.parseResult = parse(source);
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    auto diagnostics = language.language.documentValidator->validateDocument(
        document, cursiv::kNoCancel);
    return diagnostics;
  };
  const std::string source =
      cursiv::test::readFile(CURSIV_TEST_DIR "/native_features.gd");
  const auto result = parse(source);
  const auto* program = result.valueAs<ast::Program>();
  auto method = [&](std::string_view name) -> const ast::MethodDecl* {
    if (program)
      for (const auto* item : program->body) {
        if (const auto* m = cursiv::ast_cast<ast::MethodDecl>(item);
            m && m->name == name)
          return m;
      }
    return nullptr;
  };
  if (program && program->body.size() >= 6) {
    CHECK(cursiv::ast_cast<ast::ToolDecl>(program->body[0]) &&
          cursiv::ast_cast<ast::ClassNameDecl>(program->body[1]) &&
          cursiv::ast_cast<ast::Inheritance>(program->body[2]));
    const auto* signal = cursiv::ast_cast<ast::SignalDecl>(program->body[3]);
    const auto* exported =
        cursiv::ast_cast<ast::ClassVarDecl>(program->body[4]);
    const auto* rpc = cursiv::ast_cast<ast::ClassVarDecl>(program->body[5]);
    CHECK(signal && signal->params.size() == 2 &&
          signal->params[1] == "source");
    CHECK(exported && exported->isInferred && exported->exportDecl &&
          exported->exportDecl->args.size() == 2 &&
          cursiv::ast_cast<ast::UnaryOp>(exported->exportDecl->args[0]));
    CHECK(rpc && rpc->rpcMode == "remote" && rpc->name == "state");
  } else
    CHECK(!"native class declarations");
  bool triple = false, path = false, number = false, precedence = false,
       enumeration = false;
  if (program)
    for (const auto* item : program->body) {
      if (const auto* c = cursiv::ast_cast<ast::ConstDecl>(item)) {
        if (c->name == "TEXT") {
          const auto* s = cursiv::ast_cast<ast::StringLit>(c->value);
          triple = s && s->text == "\"\"\"first\n  # text\nlast\"\"\"";
        }
        if (c->name == "PATH") {
          const auto* s = cursiv::ast_cast<ast::NodePathLit>(c->value);
          path = s && s->text == "\"a/b:c\"";
        }
        if (c->name == "VALUE") {
          const auto* n = cursiv::ast_cast<ast::IntLit>(c->value);
          number = c->isInferred && n && n->text == "1_000";
        }
        if (c->name == "ORDER") {
          const auto* add = cursiv::ast_cast<ast::BinOp>(c->value);
          const auto* sub =
              add ? cursiv::ast_cast<ast::BinOp>(add->left) : nullptr;
          precedence = add && add->op == "+" && sub && sub->op == "-";
        }
      }
      if (const auto* e = cursiv::ast_cast<ast::EnumDecl>(item);
          e && e->name == "State")
        enumeration = e->items.size() == 3 && e->items[0]->name == "IDLE" &&
                      cursiv::ast_cast<ast::UnaryOp>(e->items[0]->value) &&
                      cursiv::ast_cast<ast::BinOp>(e->items[1]->value) &&
                      !e->items[2]->value;
    }
  CHECK(triple && path && number && precedence && enumeration);
  const auto* typed = method("typed");
  CHECK(typed && typed->returnType == "Outer.Inner" &&
        typed->params.size() == 1 &&
        typed->params[0]->typeHint == "Outer.Inner");
  const auto* child = method("native_child");
  const auto* ret = child && child->body.size() == 1
                        ? cursiv::ast_cast<ast::ReturnStmt>(child->body[0])
                        : nullptr;
  const auto* getnode =
      ret ? cursiv::ast_cast<ast::GetNodeExpr>(ret->value) : nullptr;
  CHECK(getnode && getnode->path == "Root/\"space name\"/Child");
  const auto* checked = method("checked");
  const auto* assertion =
      checked && checked->body.size() == 5
          ? cursiv::ast_cast<ast::AssertStmt>(checked->body[0])
          : nullptr;
  CHECK(assertion && cursiv::ast_cast<ast::CallExpr>(assertion->msg));
  const auto* delayed = method("delayed");
  const auto* local =
      delayed && !delayed->body.empty()
          ? cursiv::ast_cast<ast::LocalVarDecl>(delayed->body[0])
          : nullptr;
  const auto* yield =
      local ? cursiv::ast_cast<ast::CallExpr>(local->value) : nullptr;
  CHECK(yield && yield->args.empty() &&
        cursiv::ast_cast<ast::Name>(yield->func));
  const auto* select = method("select");
  const auto* match = select && select->body.size() == 1
                          ? cursiv::ast_cast<ast::MatchStmt>(select->body[0])
                          : nullptr;
  if (match && match->cases.size() == 4) {
    const auto* dict =
        cursiv::ast_cast<ast::DictPattern>(match->cases[0]->patterns[0]);
    const auto* array =
        cursiv::ast_cast<ast::ArrayPattern>(match->cases[1]->patterns[0]);
    const auto* negative =
        cursiv::ast_cast<ast::LiteralPattern>(match->cases[2]->patterns[0]);
    CHECK(dict && dict->openEnded && dict->items.size() == 2 &&
          cursiv::ast_cast<ast::IntLit>(dict->items[0]->key) &&
          cursiv::ast_cast<ast::BindingPattern>(dict->items[0]->value) &&
          !dict->items[1]->value && array && array->openEnded &&
          array->items.size() == 1 && negative &&
          cursiv::ast_cast<ast::UnaryOp>(negative->value));
  } else
    CHECK(!"match branches");
  CHECK(validate(source).empty());
  {
    constexpr std::string_view text = "func f(): return 8.0 / 3 as int\n";
    const auto r = parse(text);
    const auto* p = r.valueAs<ast::Program>();
    const auto* m = p && p->body.size() == 1
                        ? cursiv::ast_cast<ast::MethodDecl>(p->body[0])
                        : nullptr;
    const auto* ret = m && m->body.size() == 1
                          ? cursiv::ast_cast<ast::ReturnStmt>(m->body[0])
                          : nullptr;
    const auto* bin = ret ? cursiv::ast_cast<ast::BinOp>(ret->value) : nullptr;
    CHECK(bin && bin->op == "/" && cursiv::ast_cast<ast::CastExpr>(bin->right));
  }
  for (std::string_view header : {"class_name InlineName extends Reference\n",
                                  "tool extends Reference\n"}) {
    const auto r = parse(header);
    const auto* p = r.valueAs<ast::Program>();
    CHECK(p && p->body.size() == 2 &&
          cursiv::ast_cast<ast::Inheritance>(p->body[1]));
    CHECK(validate(header).empty());
  }
  {
    const auto r = parse("static func f(): pass\n");
    const auto* p = r.valueAs<ast::Program>();
    const auto* f = p && p->body.size() == 1
                        ? cursiv::ast_cast<ast::MethodDecl>(p->body[0])
                        : nullptr;
    CHECK(f && f->isStatic);
  }
  for (std::string_view bad :
       {"func f(a, a): pass\n", "func f(a=1,b): pass\n", "func f(): break\n",
        "var value = 1\nextends Reference\n",
        "extends Reference\nextends Reference\n",
        "var value = 1\nvar value = 2\n", "var value = \"\\q\"\n",
        "const X = 1E3\n", "func f(): return yield(1)\n",
        "var value = preload()\n", "const X = 1e___\n", "const X = 1._\n",
        "const X = 0x___\n", "const X = 0b___\n",
        "func f(value): return value as Node as Node\n",
        "func f(value): value as Node = value\n"}) {
    const auto diagnostics = validate(bad);
    CHECK(!diagnostics.empty());
    if (!diagnostics.empty()) {
      CHECK(diagnostics[0].code &&
            diagnostics[0].range.end > diagnostics[0].range.begin);
    }
  }
  for (std::string_view text : {"const X = 1.2_\n", "const X = 1e__-2_\n",
                                "const X = 0x__FF_\n", "const X = 0b__10_\n"}) {
    CHECK(validate(text).empty());
  }
}
}  // namespace code_audit
