// Installs the services of the wln language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "wln/CoreServices.hpp"
#include "wln/generated/Wln/Module.hpp"
#include "wln/validation/WlnValidator.hpp"

namespace wln {

void install_core_module(WlnCoreServices& services) {
  wln::generated::Wln::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace wln
