#include "teal/validation/TealValidator.hpp"

#include <memory>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "teal/CoreServices.hpp"

namespace teal {

void TealValidator::checkNewType(const ast::NewType& node,
                                 cursiv::ValidationAcceptor& accept) const {
  if (node.legacy)
    accept.error(node, "Use a named record/enum declaration or a type alias.",
                 "teal.legacy-type");
}
void TealValidator::checkRecord(const ast::RecordNewType& node,
                                cursiv::ValidationAcceptor& accept) const {
  if (!node.isInterface) return;
  for (const auto* nested : node.nestedTypes) {
    if (!nested) continue;
    if (const auto* record =
            cursiv::ast_cast<ast::RecordNewType>(nested->value);
        record && !record->isInterface)
      accept.error(*nested, "Interfaces cannot contain record definitions.",
                   "teal.interface-record");
  }
}
void TealValidator::checkParameters(const ast::FuncBody& node,
                                    cursiv::ValidationAcceptor& accept) const {
  bool optional = false;
  for (const auto* param : node.params) {
    if (!param) continue;
    if (optional && !param->optional)
      accept.error(*param,
                   "A required parameter cannot follow an optional one.",
                   "teal.parameter-order");
    optional = optional || param->optional;
  }
}
void TealValidator::checkFunctionType(
    const ast::FunctionSigType& node,
    cursiv::ValidationAcceptor& accept) const {
  // Without a type of its own, `...` belongs to the last parameter.
  if (!node.vararg || node.varargType || node.params.empty()) return;
  if (const auto* last = node.params.back(); last && last->optional)
    accept.error(*last, "A variadic parameter cannot be marked optional.",
                 "teal.optional-variadic");
}
void register_validation_checks(TealCoreServices& services) {
  services.validator = std::make_unique<const TealValidator>(services);
  services.validationRegistry->registerChecks<
      &TealValidator::checkNewType, &TealValidator::checkRecord,
      &TealValidator::checkParameters, &TealValidator::checkFunctionType>(
      *services.validator);
}

}  // namespace teal
