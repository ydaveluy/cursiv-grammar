// Installs the services of the agc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "agc/CoreServices.hpp"
#include "agc/generated/Agc/Module.hpp"
#include "agc/validation/AgcValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace agc {

void install_core_module(AgcCoreServices& services) {
  agc::generated::Agc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace agc
