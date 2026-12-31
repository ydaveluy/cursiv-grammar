// Installs the services of the morsecode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "morsecode/CoreServices.hpp"
#include "morsecode/generated/Morsecode/Module.hpp"
#include "morsecode/validation/MorsecodeValidator.hpp"

namespace morsecode {

void install_core_module(MorsecodeCoreServices& services) {
  morsecode::generated::Morsecode::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace morsecode
