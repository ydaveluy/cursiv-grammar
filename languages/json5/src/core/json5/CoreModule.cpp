// Installs the services of the json5 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "json5/CoreServices.hpp"
#include "json5/generated/Json5/Module.hpp"
#include "json5/validation/Json5Validator.hpp"

namespace json5 {

void install_core_module(Json5CoreServices& services) {
  json5::generated::Json5::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace json5
