#include "lua/validation/LuaValidator.hpp"

#include <deque>
#include <memory>
#include <unordered_map>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"
#include "lua/CoreServices.hpp"

namespace lua {

void LuaValidator::checkAssignTargets(
    const ast::AssignStat& stat, cursiv::ValidationAcceptor& accept) const {
  for (const ast::Expr* const target : stat.targets) {
    if (target != nullptr &&
        !target->type->derivesFrom(&cursiv::kAstTypeTag<ast::Var>))
      accept.error(*target, "cannot assign to this expression");
  }
}

void LuaValidator::checkCallStat(const ast::CallStat& stat,
                                 cursiv::ValidationAcceptor& accept) const {
  if (stat.call != nullptr &&
      !stat.call->type->derivesFrom(&cursiv::kAstTypeTag<ast::Call>))
    accept.error(*stat.call, "syntax error: function call expected");
}

void LuaValidator::checkString(const ast::StringExpr& node,
                               cursiv::ValidationAcceptor& accept) const {
  if (node.longForm) return;
  const auto text = node.value;
  const auto hex = [](char c) -> int {
    return c >= '0' && c <= '9'   ? c - '0'
           : c >= 'a' && c <= 'f' ? c - 'a' + 10
           : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                  : -1;
  };
  const auto bad = [&] {
    accept.error(node, "Invalid Lua string escape.", "lua.string-escape")
        .property<&ast::StringExpr::value>();
  };
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] != '\\') continue;
    if (++i >= text.size()) {
      bad();
      return;
    }
    const char c = text[i];
    if (std::string_view("abfnrtv\\\"'\r\n").find(c) != std::string_view::npos)
      continue;
    if (c == 'z') {
      while (i + 1 < text.size() &&
             std::string_view(" \t\r\n\f\v").find(text[i + 1]) !=
                 std::string_view::npos)
        ++i;
    } else if (c >= '0' && c <= '9') {
      unsigned value = c - '0';
      for (unsigned n = 1; n < 3 && i + 1 < text.size() && text[i + 1] >= '0' &&
                           text[i + 1] <= '9';
           ++n)
        value = value * 10 + (text[++i] - '0');
      if (value > 255) {
        bad();
        return;
      }
    } else if (c == 'x') {
      if (i + 2 >= text.size() || hex(text[i + 1]) < 0 ||
          hex(text[i + 2]) < 0) {
        bad();
        return;
      }
      i += 2;
    } else if (c == 'u') {
      if (i + 1 >= text.size() || text[++i] != '{') {
        bad();
        return;
      }
      unsigned value = 0, count = 0;
      while (i + 1 < text.size() && hex(text[i + 1]) >= 0) {
        if (value > (0x7fffffffU >> 4)) {
          bad();
          return;
        }
        value = value * 16 + static_cast<unsigned>(hex(text[++i]));
        ++count;
      }
      if (!count || i + 1 >= text.size() || text[++i] != '}') {
        bad();
        return;
      }
    } else {
      bad();
      return;
    }
  }
}
void LuaValidator::checkLocal(const ast::LocalStat& node,
                              cursiv::ValidationAcceptor& accept) const {
  bool close = false;
  for (const auto* var : node.vars) {
    if (!var->attrib.empty() && var->attrib != "const" &&
        var->attrib != "close")
      accept.error(*var, "Unknown local variable attribute.", "lua.attribute")
          .property<&ast::LocalVar::attrib>();
    if (var->attrib == "close") {
      if (close)
        accept.error(
            *var,
            "Only one to-be-closed variable is allowed per local declaration.",
            "lua.close-count");
      close = true;
    }
  }
}
void LuaValidator::checkVararg(const ast::VarargExpr& node,
                               cursiv::ValidationAcceptor& accept) const {
  for (auto* parent = node.parent; parent; parent = parent->parent)
    if (const auto* body = cursiv::ast_cast<ast::FuncBody>(parent)) {
      if (!body->vararg)
        accept.error(node, "Varargs require a vararg function.", "lua.vararg");
      return;
    }
  // A loaded Lua chunk is itself a vararg function.
}
void LuaValidator::checkBreak(const ast::BreakStat& node,
                              cursiv::ValidationAcceptor& accept) const {
  for (auto* parent = node.parent; parent; parent = parent->parent) {
    if (cursiv::ast_cast<ast::WhileStat>(parent) ||
        cursiv::ast_cast<ast::RepeatStat>(parent) ||
        cursiv::ast_cast<ast::NumericForStat>(parent) ||
        cursiv::ast_cast<ast::GenericForStat>(parent))
      return;
    if (cursiv::ast_cast<ast::FuncBody>(parent)) break;
  }
  accept.error(node, "Break requires an enclosing loop in the same function.",
               "lua.break");
}

void LuaValidator::checkGotos(const ast::Block& root,
                              cursiv::ValidationAcceptor& accept) const {
  if (root.parent && !cursiv::ast_cast<cursiv::Document>(root.parent) &&
      !cursiv::ast_cast<ast::FuncBody>(root.parent))
    return;

  struct Label {
    const ast::LabelStat* node;
    std::size_t locals;
  };
  struct Scope {
    const Scope* outer;
    std::size_t outerLocals;
    std::unordered_map<std::string_view, Label> labels{};
  };
  struct Visit {
    const cursiv::AstNode* node;
    const Scope* scope;
    std::size_t locals;
  };
  struct Jump {
    const ast::GotoStat* node;
    const Scope* scope;
    std::size_t locals;
  };
  std::deque<Scope> scopes;
  std::vector<Visit> pending{{&root, nullptr, 0}};
  std::vector<Jump> jumps;
  while (!pending.empty()) {
    const auto visit = pending.back();
    pending.pop_back();
    if (const auto* block = cursiv::ast_cast<ast::Block>(visit.node)) {
      auto& scope = scopes.emplace_back(visit.scope, visit.locals);
      auto tail = block->statements.size();
      // Trailing labels are outside the block's local scope except before
      // `until`.
      if (!cursiv::ast_cast<ast::RepeatStat>(block->parent))
        while (tail > 0 &&
               cursiv::ast_cast<ast::LabelStat>(block->statements[tail - 1]))
          --tail;

      std::size_t locals = 0;
      for (std::size_t i = 0; i < block->statements.size(); ++i) {
        const auto* statement = block->statements[i];
        if (const auto* label = cursiv::ast_cast<ast::LabelStat>(statement)) {
          auto [_, inserted] = scope.labels.try_emplace(
              label->name, Label{label, i < tail ? locals : 0});
          auto duplicate = !inserted;
          for (auto* outer = scope.outer; outer && !duplicate;
               outer = outer->outer)
            if (const auto found = outer->labels.find(label->name);
                found != outer->labels.end())
              duplicate = accept.spanOf(*found->second.node).begin <
                          accept.spanOf(*label).begin;
          if (duplicate)
            accept
                .error(*label, "A visible label already has this name.",
                       "lua.duplicate-label")
                .property<&ast::LabelStat::name>();
        } else if (const auto* jump =
                       cursiv::ast_cast<ast::GotoStat>(statement))
          jumps.push_back({jump, &scope, locals});
        else if (statement) {
          pending.push_back({statement, &scope, locals});
          if (cursiv::ast_cast<ast::LocalStat>(statement) ||
              cursiv::ast_cast<ast::LocalFunctionStat>(statement))
            ++locals;
        }
      }
    } else {
      services.astReflection->visitProperties(
          *visit.node,
          [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            if (cursiv::ast_cast<ast::Block>(&child) ||
                cursiv::ast_cast<ast::IfClause>(&child))
              pending.push_back({&child, visit.scope, visit.locals});
          });
    }
  }

  for (const auto& jump : jumps) {
    auto locals = jump.locals;
    auto* scope = jump.scope;
    for (; scope; scope = scope->outer) {
      if (const auto label = scope->labels.find(jump.node->label);
          label != scope->labels.end()) {
        if (label->second.locals > locals)
          accept
              .error(*jump.node,
                     "A goto cannot jump into the scope of a local variable.",
                     "lua.goto-scope")
              .property<&ast::GotoStat::label>();
        break;
      }
      locals = scope->outerLocals;
    }
    if (!scope)
      accept
          .error(*jump.node, "No label with this name is visible to the goto.",
                 "lua.goto-label")
          .property<&ast::GotoStat::label>();
  }
}

void register_validation_checks(LuaCoreServices& services) {
  using V = LuaValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry
      ->registerChecks<&V::checkAssignTargets, &V::checkCallStat,
                       &V::checkString, &V::checkLocal, &V::checkVararg,
                       &V::checkBreak, &V::checkGotos>(*services.validator);
}

}  // namespace lua
