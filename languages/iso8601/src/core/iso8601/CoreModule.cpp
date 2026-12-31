// Installs the services of the iso8601 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "iso8601/CoreServices.hpp"
#include "iso8601/generated/Iso8601/Module.hpp"
#include "iso8601/validation/Iso8601Validator.hpp"

namespace iso8601 {

void install_core_module(Iso8601CoreServices& services) {
  iso8601::generated::Iso8601::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace iso8601
