#include "matlab/validation/MatlabValidator.hpp"

#include <memory>

#include "cursiv/syntax-tree/AstWalk.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "matlab/CoreServices.hpp"

namespace matlab {

void MatlabValidator::checkEnd(const ast::EndExpr& end,
                               cursiv::ValidationAcceptor& accept) const {
  if (!cursiv::containerOfType<ast::IndexArg>(&end))
    accept.error(end, "'end' has a value only inside an index.");
}

void register_validation_checks(MatlabCoreServices& services) {
  using V = MatlabValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerChecks<&V::checkEnd>(*services.validator);
}

}  // namespace matlab
