#include "action/validation/ActionValidator.hpp"

#include <memory>

#include "action/CoreServices.hpp"
#include "cursiv/syntax-tree/AstWalk.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"

namespace action {

void ActionValidator::checkReturn(const ast::ReturnStmt& statement,
                                  cursiv::ValidationAcceptor& accept) const {
  const bool function =
      cursiv::containerOfType<ast::FuncRoutine>(&statement) != nullptr;
  if (function && !statement.value)
    accept.error(statement, "A function's RETURN gives a value.");
  else if (!function && statement.value)
    accept.error(statement, "A procedure's RETURN gives no value.");
}

void register_validation_checks(ActionCoreServices& services) {
  using V = ActionValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerChecks<&V::checkReturn>(
      *services.validator);
}

}  // namespace action
