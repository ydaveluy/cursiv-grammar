#include "wat/references/WatScopeProvider.hpp"

#include <string_view>

#include "cursiv/workspace/AstNodeDescription.hpp"

namespace wat {
namespace {
// The label of a `try` is out of reach of its own handlers and `delegate`.
bool isHandlerOf(const ast::Use& use, const cursiv::AstNode* target) {
  const auto* instr = cursiv::ast_cast<ast::Instr>(use.parent);
  return instr && instr->parent == target &&
         (instr->op.starts_with("catch") || instr->op == "delegate");
}

// Whether `use` follows another immediate of `instr`.
bool isAfterFirst(const ast::Instr& instr, const ast::Use& use) {
  for (const auto& arg : instr.args) {
    if (std::holds_alternative<ast::Instr*>(arg)) continue;
    const auto* other = std::get_if<ast::Use*>(&arg);
    return !other || *other != &use;
  }
  return false;
}

NameSpace nameSpaceOf(const ast::Instr& instr, const ast::Use& use) {
  const std::string_view op = instr.op;
  if (op == "call" || op == "return_call" || op == "ref.func")
    return NameSpace::Function;
  if (op.starts_with("global.")) return NameSpace::Global;
  if (op.starts_with("local.")) return NameSpace::Local;
  if (instr.endLabel == &use || op.starts_with("br") || op == "delegate" ||
      op == "rethrow" || op.starts_with("catch_all"))
    return NameSpace::Label;
  // `catch $tag $label`: the tag comes first.
  if ((op == "catch" || op == "catch_ref") && isAfterFirst(instr, use))
    return NameSpace::Label;
  return NameSpace::None;
}
}  // namespace

NameSpace nameSpaceOf(const ast::Use& use) {
  if (const auto* instr = cursiv::ast_cast<ast::Instr>(use.parent))
    return nameSpaceOf(*instr, use);
  if (const auto* export_ = cursiv::ast_cast<ast::Export>(use.parent)) {
    if (export_->kind == "func") return NameSpace::Function;
    return export_->kind == "global" ? NameSpace::Global : NameSpace::None;
  }
  // `start`, and the function lists of `elem` and `table`.
  return NameSpace::Function;
}

bool WatScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  const auto* use = cursiv::ast_cast<ast::Use>(reference.container);
  // On a name already written, completion asks from a node inside it.
  if (const auto* written = cursiv::ast_cast<ast::Use>(use->parent))
    use = written;
  const cursiv::AstNode* node = target.node;
  const auto* binding = cursiv::ast_cast<ast::Binding>(node);
  // The name of an imported function or global.
  const auto* import_ = cursiv::ast_cast<ast::Import>(node->parent);
  switch (nameSpaceOf(*use)) {
    case NameSpace::Function:
      return cursiv::ast_cast<ast::Func>(node) ||
             (import_ && import_->kind == "func");
    case NameSpace::Global:
      return cursiv::ast_cast<ast::Global>(node) ||
             (import_ && import_->kind == "global");
    case NameSpace::Local:
      return binding && cursiv::ast_cast<ast::Func>(binding->parent);
    case NameSpace::Label:
      return cursiv::ast_cast<ast::Instr>(node) && !isHandlerOf(*use, node);
    case NameSpace::None:
      return false;
  }
  return false;
}

}  // namespace wat
