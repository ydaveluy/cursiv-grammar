#pragma once

#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_set>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/utils/JsonValue.hpp"
#include "native_cases.hpp"
#include "pddl/CoreServices.hpp"
#include "pddl/ast.hpp"
#include "pddl/generated/Pddl/Module.hpp"

namespace pddl_native_regression_detail {
namespace ast = pddl::ast;

static_assert(std::is_same_v<decltype(ast::Expr{}.number), std::string_view>);
static_assert(
    std::is_same_v<decltype(ast::InitElement{}.timestamp), std::string_view>);
static_assert(
    std::is_same_v<decltype(ast::InitElement{}.value), std::string_view>);
static_assert(
    std::is_same_v<decltype(ast::Constraint{}.num1), std::string_view>);
static_assert(
    std::is_same_v<decltype(ast::Constraint{}.num2), std::string_view>);

using J = cursiv::JsonValue;
inline J dump(const cursiv::AstNode*);
template <class T>
J value(const T& v) {
  using U = std::remove_cvref_t<T>;
  if constexpr (std::is_same_v<U, std::monostate>)
    return nullptr;
  else if constexpr (std::is_same_v<U, std::string_view>)
    return v;
  else if constexpr (requires { v.refText; })
    return v.refText;
  else if constexpr (std::is_enum_v<U>)
    return int(v);
  else if constexpr (std::is_pointer_v<U>)
    return dump(v);
  else if constexpr (requires { std::variant_size<U>::value; })
    return std::visit([](const auto& x) { return value(x); }, v);
  else if constexpr (requires {
                       v.begin();
                       v.end();
                     }) {
    J::Array a;
    for (const auto& x : v) a.push_back(value(x));
    return a;
  } else if constexpr (std::is_floating_point_v<U>) {
    if (!std::isfinite(v)) return "non-finite";
    return v;
  } else
    return J(v);
}
inline J dump(const cursiv::AstNode* n) {
  if (!n) return nullptr;
  if (auto* x = cursiv::ast_cast<pddl::ast::Name>(n)) return value(x->name);
  if (auto* x = cursiv::ast_cast<pddl::ast::Term>(n))
    return J::Object{{"_type", "Term"}, {"name", value(x->name)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::Type>(n))
    return J::Object{{"_type", "Type"}, {"names", value(x->names)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::TypedGroup>(n))
    return J::Object{{"_type", "TypedGroup"},
                     {"names", value(x->names)},
                     {"type", value(x->type)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::TypedList>(n))
    return J::Object{{"_type", "TypedList"},
                     {"groups", value(x->groups)},
                     {"untyped", value(x->untyped)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::AtomicFormula>(n))
    return J::Object{{"_type", "AtomicFormula"},
                     {"predicate", value(x->predicate)},
                     {"args", value(x->args)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::PredicateDecl>(n))
    return J::Object{{"_type", "PredicateDecl"},
                     {"name", value(x->name)},
                     {"parameters", value(x->parameters)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::FunctionDecl>(n))
    return J::Object{{"_type", "FunctionDecl"},
                     {"name", value(x->name)},
                     {"parameters", value(x->parameters)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::FunctionGroup>(n))
    return J::Object{{"_type", "FunctionGroup"},
                     {"functions", value(x->functions)},
                     {"isNumberTyped", value(x->isNumberTyped)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::NameLiteral>(n))
    return J::Object{{"_type", "NameLiteral"},
                     {"negated", value(x->negated)},
                     {"atom", value(x->atom)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::InitElement>(n))
    return J::Object{
        {"_type", "InitElement"},       {"literal", value(x->literal)},
        {"isTimed", value(x->isTimed)}, {"timestamp", value(x->timestamp)},
        {"head", value(x->head)},       {"value", value(x->value)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::Expr>(n))
    return J::Object{{"_type", "Expr"},
                     {"number", value(x->number)},
                     {"isDuration", value(x->isDuration)},
                     {"isTotalTime", value(x->isTotalTime)},
                     {"violatedName", value(x->violatedName)},
                     {"arith", value(x->arith)},
                     {"operands", value(x->operands)},
                     {"head", value(x->head)},
                     {"variable", value(x->variable)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::GoalFormula>(n))
    return J::Object{{"_type", "GoalFormula"},
                     {"atom", value(x->atom)},
                     {"isOr", value(x->isOr)},
                     {"operands", value(x->operands)},
                     {"notBody", value(x->notBody)},
                     {"left", value(x->left)},
                     {"right", value(x->right)},
                     {"isForall", value(x->isForall)},
                     {"parameters", value(x->parameters)},
                     {"quantBody", value(x->quantBody)},
                     {"compareOp", value(x->compareOp)},
                     {"leftExpr", value(x->leftExpr)},
                     {"rightExpr", value(x->rightExpr)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::Constraint>(n))
    return J::Object{
        {"_type", "Constraint"},          {"op", value(x->op)},
        {"operands", value(x->operands)}, {"parameters", value(x->parameters)},
        {"body", value(x->body)},         {"num1", value(x->num1)},
        {"num2", value(x->num2)},         {"goal1", value(x->goal1)},
        {"goal2", value(x->goal2)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::PrefConstraint>(n))
    return J::Object{{"_type", "PrefConstraint"},
                     {"operands", value(x->operands)},
                     {"parameters", value(x->parameters)},
                     {"body", value(x->body)},
                     {"isPreference", value(x->isPreference)},
                     {"name", value(x->name)},
                     {"constraint", value(x->constraint)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::DaGoal>(n))
    return J::Object{{"_type", "DaGoal"},
                     {"operands", value(x->operands)},
                     {"parameters", value(x->parameters)},
                     {"body", value(x->body)},
                     {"name", value(x->name)},
                     {"timeSpecifier", value(x->timeSpecifier)},
                     {"interval", value(x->interval)},
                     {"goal", value(x->goal)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::Effect>(n))
    return J::Object{{"_type", "Effect"},
                     {"operands", value(x->operands)},
                     {"isOneOf", value(x->isOneOf)},
                     {"parameters", value(x->parameters)},
                     {"body", value(x->body)},
                     {"condition", value(x->condition)},
                     {"daCondition", value(x->daCondition)},
                     {"consequence", value(x->consequence)},
                     {"assignOp", value(x->assignOp)},
                     {"head", value(x->head)},
                     {"value", value(x->value)},
                     {"negated", value(x->negated)},
                     {"timeSpecifier", value(x->timeSpecifier)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::Duration>(n))
    return J::Object{{"_type", "Duration"},
                     {"operands", value(x->operands)},
                     {"compareOp", value(x->compareOp)},
                     {"value", value(x->value)},
                     {"timeSpecifier", value(x->timeSpecifier)},
                     {"body", value(x->body)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::ActionDef>(n))
    return J::Object{{"_type", "ActionDef"},
                     {"name", value(x->name)},
                     {"parameters", value(x->parameters)},
                     {"hasPrecondition", value(x->hasPrecondition)},
                     {"hasEffect", value(x->hasEffect)},
                     {"precondition", value(x->precondition)},
                     {"effect", value(x->effect)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::DurativeActionDef>(n))
    return J::Object{{"_type", "DurativeActionDef"},
                     {"name", value(x->name)},
                     {"parameters", value(x->parameters)},
                     {"hasCondition", value(x->hasCondition)},
                     {"hasEffect", value(x->hasEffect)},
                     {"duration", value(x->duration)},
                     {"condition", value(x->condition)},
                     {"effect", value(x->effect)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::DerivedDef>(n))
    return J::Object{{"_type", "DerivedDef"},
                     {"name", value(x->name)},
                     {"parameters", value(x->parameters)},
                     {"body", value(x->body)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::Domain>(n))
    return J::Object{{"_type", "Domain"},
                     {"name", value(x->name)},
                     {"requirements", value(x->requirements)},
                     {"types", value(x->types)},
                     {"constants", value(x->constants)},
                     {"predicates", value(x->predicates)},
                     {"functionGroups", value(x->functionGroups)},
                     {"constraints", value(x->constraints)},
                     {"structures", value(x->structures)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::Problem>(n))
    return J::Object{{"_type", "Problem"},
                     {"name", value(x->name)},
                     {"domainName", value(x->domainName)},
                     {"requirements", value(x->requirements)},
                     {"objects", value(x->objects)},
                     {"init", value(x->init)},
                     {"goal", value(x->goal)},
                     {"constraints", value(x->constraints)},
                     {"hasMetric", value(x->hasMetric)},
                     {"metricOptimization", value(x->metricOptimization)},
                     {"metricExpr", value(x->metricExpr)}};
  if (auto* x = cursiv::ast_cast<pddl::ast::Document>(n))
    return J::Object{{"_type", "Document"}, {"content", value(x->content)}};
  return "unknown-node";
}

inline const ast::ActionDef* action(const ast::Document& doc) {
  const auto* domain = std::get_if<ast::Domain*>(&doc.content);
  if (!domain || !*domain || (*domain)->structures.empty()) return nullptr;
  const auto* item = std::get_if<ast::ActionDef*>(&(*domain)->structures[0]);
  return item ? *item : nullptr;
}

inline std::string_view atom(const ast::GoalFormula* node) {
  return node && node->atom ? node->atom->predicate.refText
                            : std::string_view{};
}
inline std::string_view atom(const ast::Effect* node) {
  return node && node->head ? node->head->predicate.refText
                            : std::string_view{};
}

inline void typed_checks(const NativeCase& c, const ast::Document& doc) {
  const auto* a = action(doc);
  if (!c.exactNumber.empty()) {
    const auto* p = std::get_if<ast::Problem*>(&doc.content);
    const std::string_view number =
        a && a->effect && a->effect->value  ? a->effect->value->number
        : p && *p && (*p)->init.size() == 1 ? (*p)->init[0]->value
                                            : std::string_view{};
    CHECK(number == c.exactNumber);
  }
  if (c.name == "legacy-binary" || c.name == "legacy-nary") {
    const auto* n = a && a->effect ? a->effect->value : nullptr;
    const std::size_t count = c.name == "legacy-binary" ? 2 : 3;
    REQUIRE(n);
    CHECK(n->arith == ast::ArithOp::Add);
    REQUIRE(n->operands.size() == count);
    CHECK(n->operands[0]->number == "1");
    CHECK(n->operands[1]->number == "2");
    if (count == 3) CHECK(n->operands[2]->number == "3");
  }
  if (c.name == "numeric-8" || c.name == "legacy-unary-minus") {
    const auto* n = a && a->effect ? a->effect->value : nullptr;
    REQUIRE(n);
    CHECK(n->arith == ast::ArithOp::Sub);
    REQUIRE(n->operands.size() == 1);
    CHECK(n->operands[0]->number == "5");
  }
  if (c.name == "metric-41") {
    const auto* p = std::get_if<ast::Problem*>(&doc.content);
    const auto* n = p && *p ? (*p)->metricExpr : nullptr;
    REQUIRE(n);
    CHECK(n->arith == ast::ArithOp::Sub);
    REQUIRE(n->operands.size() == 1);
    CHECK(n->operands[0]->number == "5");
  }
  if (c.name == "oneof-24" || c.name == "oneof-25" || c.name == "oneof-27" ||
      c.name == "bad-oneof" || c.name == "missing-oneof-requirement") {
    const std::size_t count = c.name == "oneof-25"    ? 1
                              : c.name == "bad-oneof" ? 0
                                                      : 2;
    REQUIRE(a);
    REQUIRE(a->effect);
    CHECK(a->effect->isOneOf);
    REQUIRE(a->effect->operands.size() == count);
    if (c.name == "oneof-25") CHECK(atom(a->effect->operands[0]) == "p");
  }
  if (c.name == "oneof-26") {
    const auto* n = a ? a->effect : nullptr;
    REQUIRE(n);
    CHECK(!n->isOneOf);
    REQUIRE(n->operands.size() == 2);
    CHECK(atom(n->operands[0]) == "p");
    CHECK(n->operands[1]->isOneOf);
    REQUIRE(n->operands[1]->operands.size() == 2);
    CHECK(atom(n->operands[1]->operands[0]) == "q");
    REQUIRE(atom(n->operands[1]->operands[1]) == "p");
    CHECK(n->operands[1]->operands[1]->negated);
  }
  if (c.name == "nested-and") {
    const auto* n = a ? a->precondition : nullptr;
    REQUIRE(n);
    CHECK(!n->isOr);
    REQUIRE(n->operands.size() == 2);
    CHECK(atom(n->operands[0]) == "p");
    const auto* inner = n->operands[1];
    REQUIRE(inner);
    CHECK(!inner->isOr);
    REQUIRE(inner->operands.size() == 2);
    CHECK(atom(inner->operands[0]) == "q");
    CHECK(atom(inner->operands[1]) == "p");
  }
  if (c.name == "repeated-effects") {
    const auto* n = a ? a->effect : nullptr;
    REQUIRE(n);
    CHECK(!n->isOneOf);
    REQUIRE(n->operands.size() == 3);
    CHECK(atom(n->operands[0]) == "p");
    CHECK(atom(n->operands[1]) == "q");
    CHECK(atom(n->operands[2]) == "p");
  }
  if (c.name == "empty-explicit") {
    REQUIRE(a);
    CHECK(a->hasPrecondition);
    CHECK(a->hasEffect);
    CHECK(!a->precondition);
    CHECK(!a->effect);
  }
  if (c.name == "empty-and") {
    REQUIRE(a);
    CHECK(a->hasPrecondition);
    CHECK(a->hasEffect);
    REQUIRE(a->precondition);
    REQUIRE(a->effect);
    CHECK(!a->precondition->isOr);
    CHECK(a->precondition->operands.empty());
    CHECK(!a->effect->isOneOf);
    CHECK(a->effect->operands.empty());
  }
  if (c.name == "oracle-missing-precondition") {
    REQUIRE(a);
    CHECK(!a->hasPrecondition);
    CHECK(!a->precondition);
    CHECK(a->hasEffect);
    CHECK(a->effect);
  }
  if (c.name == "oracle-missing-effect") {
    REQUIRE(a);
    CHECK(!a->hasEffect);
    CHECK(!a->effect);
    CHECK(a->hasPrecondition);
    CHECK(a->precondition);
  }
  if (c.name == "problem-values") {
    const auto* p = std::get_if<ast::Problem*>(&doc.content);
    REQUIRE(p);
    REQUIRE(*p);
    REQUIRE((*p)->init.size() == 3);
    CHECK((*p)->init[2]->value == "9007199254740993");
  }
}
}  // namespace pddl_native_regression_detail

inline void native_regressions() {
  using namespace pddl_native_regression_detail;
  const auto language = cursiv::createLanguage<pddl::PddlCoreServices,
                                               pddl::PddlSharedCoreServices,
                                               pddl::install_core_module>();
  const auto factory = pddl::generated::Pddl::createParser();
  unsigned nativePositive = 0, runtimeNegative = 0;
  for (const auto& c : nativeCases) {
    // ParseResult borrows source text: keep it alive through every AST read.
    const std::string source(c.source);
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    REQUIRE(!c.requireClean || (result.accepted && !result.cst().recovered() &&
                                result.diagnostics.empty()));
    CHECK(result.cst().text() == source);
    const auto* doc = result.valueAs<ast::Document>();
    REQUIRE(!c.requireClean || doc);
    if (result.value) CHECK(!result.value->parent);
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto captured = [&](std::string_view text) {
      if (text.empty()) return true;
      const auto at = reinterpret_cast<std::uintptr_t>(text.data());
      const auto base = reinterpret_cast<std::uintptr_t>(source.data());
      return at >= base && at - base <= source.size() &&
             text.size() <= source.size() - (at - base);
    };
    const auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      REQUIRE(seen.insert(&n).second);
      REQUIRE(n.cstNodeId < result.cst().size());
      const auto& span = result.cst()[n.cstNodeId];
      CHECK(span.begin <= span.end);
      CHECK(span.end <= source.size());
      if (const auto* x = cursiv::ast_cast<ast::Expr>(&n)) {
        CHECK(captured(x->number));
        CHECK(captured(x->variable.refText));
        CHECK(captured(x->violatedName));
      }
      if (const auto* x = cursiv::ast_cast<ast::InitElement>(&n)) {
        CHECK(captured(x->timestamp));
        CHECK(captured(x->value));
      }
      if (const auto* x = cursiv::ast_cast<ast::Constraint>(&n)) {
        CHECK(captured(x->num1));
        CHECK(captured(x->num2));
      }
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == &n);
            CHECK(result.cst().contains(n.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    if (result.value) walk(walk, *result.value);
    REQUIRE(seen.size() == result.nodes().size());
    const auto second = factory->parse(source, cursiv::kNoCancel);
    CHECK(second.accepted == result.accepted);
    CHECK(second.cst().recovered() == result.cst().recovered());
    REQUIRE(second.diagnostics.size() == result.diagnostics.size());
    CHECK(second.cst().text() == source);
    CHECK(dump(second.value) == dump(result.value));
    if (doc) typed_checks(c, *doc);
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    for (const auto& d : validation.diagnostics) {
      REQUIRE(d.range.begin <= d.range.end);
      CHECK(d.range.end <= source.size());
    }
    if (!c.diagnostic.empty()) {
      ++runtimeNegative;
      REQUIRE(validation.diagnostics.size() == 1);
      const auto& d = validation.diagnostics[0];
      REQUIRE(d.code);
      REQUIRE(d.code->isString());
      CHECK(d.code->string() == c.diagnostic);
      CHECK(d.range.begin == c.diagnosticBegin);
      CHECK(d.range.end == c.diagnosticBegin + c.diagnosticLength);
      REQUIRE(d.range.begin != d.range.end);
    } else
      REQUIRE(!c.requireClean || validation.diagnostics.empty());
    nativePositive += c.nativePositive;
  }
  CHECK(nativePositive == 59);
  CHECK(runtimeNegative == 9);
}
