// Installs the services of the ron language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "ron/CoreServices.hpp"
#include "ron/generated/Ron/Module.hpp"
#include "ron/validation/RonValidator.hpp"

namespace ron {

void install_core_module(RonCoreServices& services) {
  ron::generated::Ron::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace ron
