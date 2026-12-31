// Installs the services of the racketisl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "racketisl/CoreServices.hpp"
#include "racketisl/generated/RacketIsl/Module.hpp"
#include "racketisl/validation/RacketIslValidator.hpp"

namespace racketisl {

void install_core_module(RacketIslCoreServices& services) {
  racketisl::generated::RacketIsl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace racketisl
