#include "wren/validation/WrenValidator.hpp"

#include <memory>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "wren/CoreServices.hpp"

namespace wren {

void WrenValidator::checkAssignment(const ast::AssignStat& node,
                                    cursiv::ValidationAcceptor& accept) const {
  if (!node.target) return;
  const auto* kind = node.target->type;
  const bool name = kind == &cursiv::kAstTypeTag<ast::NameExpr>;
  if (name) {
    const auto text = static_cast<const ast::NameExpr&>(*node.target).name;
    if (text == "this" || text == "super" ||
        (node.isVar && text.starts_with("_")))
      accept
          .error(node, "Expected an assignable variable name",
                 "wren.assignment")
          .property<&ast::AssignStat::target>();
  }
  if ((node.isVar && !name) ||
      (!name && kind != &cursiv::kAstTypeTag<ast::FieldExpr> &&
       kind != &cursiv::kAstTypeTag<ast::IndexExpr>))
    accept
        .error(node, "Expected an assignable variable, property or subscript",
               "wren.assignment")
        .property<&ast::AssignStat::target>();
}

void WrenValidator::checkMember(const ast::Member& node,
                                cursiv::ValidationAcceptor& accept) const {
  const ast::Block* body = nullptr;
  std::vector<std::string_view> params;
  const auto collect = [&](const auto& member) {
    body = member.body;
    if constexpr (requires { member.params; })
      params.assign(member.params.begin(), member.params.end());
    if constexpr (requires { member.param; }) params.push_back(member.param);
    if constexpr (requires { member.valueParam; })
      params.push_back(member.valueParam);
  };
  if (node.type == &cursiv::kAstTypeTag<ast::ConstructorDef>) {
    collect(static_cast<const ast::ConstructorDef&>(node));
    if (node.isStatic)
      accept.error(node, "A constructor cannot be static", "wren.constructor");
  } else if (node.type == &cursiv::kAstTypeTag<ast::MethodDef>)
    collect(static_cast<const ast::MethodDef&>(node));
  else if (node.type == &cursiv::kAstTypeTag<ast::GetterDef>)
    collect(static_cast<const ast::GetterDef&>(node));
  else if (node.type == &cursiv::kAstTypeTag<ast::SetterDef>)
    collect(static_cast<const ast::SetterDef&>(node));
  else if (node.type == &cursiv::kAstTypeTag<ast::SubscriptGetDef>)
    collect(static_cast<const ast::SubscriptGetDef&>(node));
  else if (node.type == &cursiv::kAstTypeTag<ast::SubscriptSetDef>)
    collect(static_cast<const ast::SubscriptSetDef&>(node));
  if (node.isForeign && body)
    accept.error(node, "A foreign method cannot have a body", "wren.body");
  if (!node.isForeign && !body)
    accept.error(node, "A method needs a body", "wren.body");
  if (params.size() > 16)
    accept.error(node, "A method accepts at most 16 parameters",
                 "wren.parameters");
  std::unordered_set<std::string_view> names;
  for (auto name : params)
    if (!names.insert(name).second)
      accept.error(node, "Duplicate parameter name", "wren.parameters");
}

void register_validation_checks(WrenCoreServices& services) {
  services.validator = std::make_unique<const WrenValidator>(services);
  services.validationRegistry->registerChecks<&WrenValidator::checkMember,
                                              &WrenValidator::checkAssignment>(
      *services.validator);
}

}  // namespace wren
