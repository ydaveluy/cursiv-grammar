// Installs the services of the alpaca language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "alpaca/CoreServices.hpp"
#include "alpaca/generated/Alpaca/Module.hpp"
#include "alpaca/references/AlpacaScopeProvider.hpp"
#include "alpaca/validation/AlpacaValidator.hpp"

namespace alpaca {

void install_core_module(AlpacaCoreServices& services) {
  alpaca::generated::Alpaca::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<AlpacaScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace alpaca
