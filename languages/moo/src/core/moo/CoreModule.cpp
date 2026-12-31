// Installs the services of the moo language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "moo/CoreServices.hpp"
#include "moo/generated/Moo/Module.hpp"
#include "moo/validation/MooValidator.hpp"

namespace moo {

void install_core_module(MooCoreServices& services) {
  moo::generated::Moo::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace moo
