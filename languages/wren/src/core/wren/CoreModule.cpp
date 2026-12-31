// Installs the services of the wren language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "wren/CoreServices.hpp"
#include "wren/generated/Wren/Module.hpp"
#include "wren/validation/WrenValidator.hpp"

namespace wren {

void install_core_module(WrenCoreServices& services) {
  wren::generated::Wren::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace wren
