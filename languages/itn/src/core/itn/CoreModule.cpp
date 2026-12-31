// Installs the services of the itn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "itn/CoreServices.hpp"
#include "itn/generated/Itn/Module.hpp"
#include "itn/validation/ItnValidator.hpp"

namespace itn {

void install_core_module(ItnCoreServices& services) {
  itn::generated::Itn::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace itn
