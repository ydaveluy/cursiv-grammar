#include <string_view>
#include <unordered_set>

#include "NativeCases.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "xpath/CoreServices.hpp"
#include "xpath/ast.hpp"
namespace a = xpath::ast;

namespace {

void the_examples_parse() {
  const auto lang = cursiv::createLanguage<xpath::XpathCoreServices,
                                           xpath::XpathSharedCoreServices,
                                           xpath::install_core_module>();

  auto unwrap = [](a::Expr* p) -> a::Expr* {
    auto* s = cursiv::ast_cast<a::SequenceExpr>(p);
    return s && s->items.size() == 1 ? s->items[0] : p;
  };
  for (const auto& c : cases) {
    const std::string_view id = c.name, text = c.source;
    if (id == "uri-invalid-local-colon") {
      const auto invalid = lang.language.parser->parse(text, cursiv::kNoCancel);
      CHECK(!invalid.accepted || invalid.cst().recovered() ||
            !invalid.diagnostics.empty());
      continue;
    }
    auto r = cursiv::test::expectCleanParse(*lang.language.parser, text);

    CHECK(r.cst().text() == text);
    auto* d = cursiv::ast_cast<a::Document>(r.value);
    CHECK(d && !d->expressions.empty());
    if (!d || d->expressions.empty()) continue;
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      lang.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     r.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *d);
    CHECK(owned && seen.size() == r.nodes().size());
    a::Expr* e = unwrap(d->expressions[0]);
    if (id.starts_with("integer")) {
      auto* n = cursiv::ast_cast<a::IntegerLit>(e);
      CHECK(n && n->raw == text);
    }
    if (id.starts_with("decimal")) {
      auto* n = cursiv::ast_cast<a::DecimalLit>(e);
      CHECK(n && n->raw == text);
    }
    if (id.starts_with("double")) {
      auto* n = cursiv::ast_cast<a::DoubleLit>(e);
      CHECK(n && n->raw == text);
    }
    if (id == "arity-huge") {
      auto* n = cursiv::ast_cast<a::NamedFunctionRef>(e);
      CHECK(n && n->name == "fn:concat" && n->arity == "18446744073709551616");
    }
    if (id == "precedence") {
      auto* n = cursiv::ast_cast<a::BinaryExpr>(e);
      auto* l = n ? cursiv::ast_cast<a::BinaryExpr>(n->left) : nullptr;
      auto* m = l ? cursiv::ast_cast<a::BinaryExpr>(l->right) : nullptr;
      auto* q = n ? cursiv::ast_cast<a::BinaryExpr>(n->right) : nullptr;
      CHECK(n && n->op == a::BinOp::sub && l && l->op == a::BinOp::add && m &&
            m->op == a::BinOp::mul && q && q->op == a::BinOp::div_);
    }
    if (id == "left-assoc") {
      auto* n = cursiv::ast_cast<a::BinaryExpr>(e);
      auto* l = n ? cursiv::ast_cast<a::BinaryExpr>(n->left) : nullptr;
      CHECK(n && l && n->op == a::BinOp::sub && l->op == a::BinOp::sub);
    }
    if (id == "unary-arrow") {
      auto* n = cursiv::ast_cast<a::ArrowExpr>(e);
      CHECK(n && cursiv::ast_cast<a::UnaryExpr>(n->base) &&
            n->steps.size() == 1 && n->steps[0]->name == "abs" &&
            n->steps[0]->args && n->steps[0]->args->positional.empty());
    }
    if (id == "map-lookup") {
      auto* n = cursiv::ast_cast<a::PostfixExpr>(e);
      auto* m = n ? cursiv::ast_cast<a::MapConstructor>(n->base) : nullptr;
      CHECK(m && m->entries.size() == 2 && n->suffixes.size() == 1);
      if (m && m->entries.size() == 2) {
        auto* k = cursiv::ast_cast<a::StringLit>(m->entries[1]->key);
        auto* v = cursiv::ast_cast<a::IntegerLit>(m->entries[1]->value);
        CHECK(k && k->value == "b" && v && v->raw == "2");
      }
    }
    if (id == "instance-function-zero") {
      auto* n = cursiv::ast_cast<a::InstanceOfExpr>(e);
      auto* t = n && n->type ? n->type->itemType : nullptr;
      CHECK(t && t->name == "function" && t->params.empty() && t->returnType &&
            t->returnType->itemType &&
            t->returnType->itemType->name == "xs:integer");
    }
    auto v = cursiv::test::validationHelper(lang.language, std::string(text));
    const char* expected =
        id == "duplicate-param" ? "xpath.duplicate-parameter"
        : (id == "reserved-switch" || id == "reserved-typeswitch")
            ? "xpath.reserved-function"
            : nullptr;
    CHECK(expected ? v.diagnostics.size() == 1 : v.diagnostics.empty());
    if (expected && v.diagnostics.size() == 1) {
      const auto& diag = v.diagnostics[0];
      CHECK(diag.code && diag.code->isString() &&
            diag.code->string() == expected &&
            diag.range.begin < diag.range.end && diag.range.end <= text.size());
    }
  }
}

void qualified_names() {
  const auto lang = cursiv::createLanguage<xpath::XpathCoreServices,
                                           xpath::XpathSharedCoreServices,
                                           xpath::install_core_module>();
  for (const auto* text :
       {"map{Q{urn:test}key:value}", "function($x,$Q{urn:test}x){1}",
        "function($Q{urn:test}x,$Q{urn:other}x){1}"})
    CHECK(cursiv::test::validationHelper(lang.language, text).diagnostics.empty());
  for (const auto* text : {"function($x,$Q{}x){1}", "function($Q{ }x,$x){1}",
                           "function($Q{u v}x,$Q{ u \tv }x){1}"}) {
    const auto result = cursiv::test::validationHelper(lang.language, text);
    REQUIRE(result.diagnostics.size() == 1);
    const auto& code = result.diagnostics.front().code;
    CHECK(code && code->isString() && code->string() == "xpath.duplicate-parameter");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  qualified_names();
  return cursiv::test::report("xpath_native_values_test");
}
