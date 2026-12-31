// Installs the services of the hexpat language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "hexpat/CoreServices.hpp"
#include "hexpat/generated/Hexpat/Module.hpp"
#include "hexpat/validation/HexpatValidator.hpp"

namespace hexpat {

void install_core_module(HexpatCoreServices& services) {
  hexpat::generated::Hexpat::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace hexpat
