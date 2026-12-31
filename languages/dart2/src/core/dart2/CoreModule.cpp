// Installs the services of the dart2 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "dart2/CoreServices.hpp"
#include "dart2/generated/Dart2/Module.hpp"
#include "dart2/validation/Dart2Validator.hpp"

namespace dart2 {

void install_core_module(Dart2CoreServices& services) {
  dart2::generated::Dart2::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace dart2
