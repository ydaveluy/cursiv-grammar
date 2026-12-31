#include "sparql/validation/SparqlValidator.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <variant>

#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"
#include "sparql/CoreServices.hpp"

namespace sparql {

void SparqlValidator::checkPrefixesUnique(
    const ast::Prologue& prologue, cursiv::ValidationAcceptor& accept) const {
  if (prologue.prefixes.size() < 2) return;
  std::unordered_set<std::string_view> names;
  for (const ast::PrefixDecl* const decl : prologue.prefixes)
    if (!names.insert(decl->name).second)
      accept
          .error(*decl, "A prefix may not be declared more than once.",
                 "sparql.prefix.duplicate")
          .property<&ast::PrefixDecl::name>();
}

void SparqlValidator::checkBuiltInCall(
    const ast::BuiltInCall& call, cursiv::ValidationAcceptor& accept) const {
  const bool two = call.fn == ast::BuiltIn::lang_matches ||
                   call.fn == ast::BuiltIn::same_term;
  const std::size_t minimum = two || call.fn == ast::BuiltIn::regex ? 2 : 1;
  const std::size_t maximum = call.fn == ast::BuiltIn::regex ? 3 : minimum;
  if (call.args.size() < minimum || call.args.size() > maximum)
    accept.error(
        call,
        "This builtin expects " + std::to_string(minimum) +
            (minimum != maximum ? " to " + std::to_string(maximum) : "") +
            " argument(s).",
        "sparql.builtin.arity");
  if (call.fn != ast::BuiltIn::bound || call.args.size() != 1) return;
  const auto* var = cursiv::ast_cast<ast::Var>(call.args.front());
  if (var) {
    const auto name = accept.propertySpan(*var, "name", 0);
    if (!name || name->begin == accept.spanOf(*var).begin) return;
  }
  accept.error(call, "BOUND expects a variable.", "sparql.bound.variable");
}

void SparqlValidator::checkBlankNodeScopes(
    const ast::Query& query, cursiv::ValidationAcceptor& accept) const {
  const auto* where =
      std::visit([](const auto* form) { return form ? form->where : nullptr; },
                 query.form);
  if (!where) return;
  if (where->cstNodeId != cursiv::kNoNode) {
    const auto& cst = accept.document().parseResult.cst();
    const auto text = cst.spelling(where->cstNodeId);
    if (text.find("_:") == text.npos) return;
  }

  std::unordered_map<std::string_view, const ast::Triple*> labels;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node,
                         const ast::Triple* block) -> void {
    if (const auto* blank = cursiv::ast_cast<ast::BlankNode>(&node)) {
      if (!block || blank->label.empty()) return;
      if (labels.try_emplace(blank->label, block).first->second != block)
        accept.error(*blank,
                     "A blank node label belongs to one basic graph pattern.",
                     "sparql.blank-node.scope");
      return;
    }
    const bool group = cursiv::ast_cast<ast::GroupGraphPattern>(&node);
    services.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          if (group) {
            // FILTER leaves the current basic graph pattern open.
            if (cursiv::ast_cast<ast::Filter>(&child)) return;
            const auto* triple = cursiv::ast_cast<ast::Triple>(&child);
            if (!block || !triple) block = triple;
          }
          self(self, child, block);
        });
  };
  visit(visit, *where, nullptr);
}

void register_validation_checks(SparqlCoreServices& services) {
  using V = SparqlValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerChecks<
      &V::checkPrefixesUnique, &V::checkBuiltInCall, &V::checkBlankNodeScopes>(
      *services.validator);
}

}  // namespace sparql
