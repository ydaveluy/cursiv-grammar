#include "pike/validation/PikeValidator.hpp"

#include <memory>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "pike/CoreServices.hpp"
#include "pike/Integer.hpp"

namespace pike {

void PikeValidator::checkNumber(const ast::NumberLit& node,
                                cursiv::ValidationAcceptor& accept) const {
  if (!integer_value(node.value))
    accept.error(node, "Invalid digit in an integer literal.", "pike.integer")
        .property<&ast::NumberLit::value>();
}

// Only a prototype, a lambda or a local function may have unnamed parameters.
void PikeValidator::checkArgument(const ast::Argument& node,
                                  cursiv::ValidationAcceptor& accept) const {
  const auto* const owner = node.parent;
  if (node.name.empty() && !cursiv::ast_cast<ast::FunctionDeclaration>(owner) &&
      !cursiv::ast_cast<ast::LambdaExpr>(owner) &&
      !cursiv::ast_cast<ast::LocalDeclaration>(owner->parent))
    accept.error(node, "Missing name for argument.", "pike.argument");
}

void register_validation_checks(PikeCoreServices& services) {
  services.validator = std::make_unique<const PikeValidator>(services);
  services.validationRegistry->registerChecks<&PikeValidator::checkNumber,
                                              &PikeValidator::checkArgument>(
      *services.validator);
}

}  // namespace pike
