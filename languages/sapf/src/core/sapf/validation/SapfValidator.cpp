#include "sapf/validation/SapfValidator.hpp"

#include <memory>
#include <string_view>
#include <unordered_set>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "sapf/CoreServices.hpp"

namespace sapf {

void SapfValidator::checkUniqueParams(
    const ast::FunctionLiteral& function,
    cursiv::ValidationAcceptor& accept) const {
  std::unordered_set<std::string_view> seen;
  for (const ast::Param* param : function.params)
    if (!seen.insert(param->name).second)
      accept.error(function, "Duplicate parameter name.");
}

void register_validation_checks(SapfCoreServices& services) {
  using V = SapfValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerChecks<&V::checkUniqueParams>(
      *services.validator);
}

}  // namespace sapf
