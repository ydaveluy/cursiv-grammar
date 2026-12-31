// Installs the services of the fdo91 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "fdo91/CoreServices.hpp"
#include "fdo91/generated/Fdo91/Module.hpp"
#include "fdo91/validation/Fdo91Validator.hpp"

namespace fdo91 {

void install_core_module(Fdo91CoreServices& services) {
  fdo91::generated::Fdo91::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace fdo91
