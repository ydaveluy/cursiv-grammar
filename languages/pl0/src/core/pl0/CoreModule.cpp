// Installs the services of the pl0 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "pl0/CoreServices.hpp"
#include "pl0/generated/Pl0/Module.hpp"
#include "pl0/references/Pl0ScopeProvider.hpp"
#include "pl0/validation/Pl0Validator.hpp"

namespace pl0 {

void install_core_module(Pl0CoreServices& services) {
  pl0::generated::Pl0::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<Pl0ScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace pl0
