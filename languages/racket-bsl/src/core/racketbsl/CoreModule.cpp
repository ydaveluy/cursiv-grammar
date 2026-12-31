// Installs the services of the racketbsl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "racketbsl/CoreServices.hpp"
#include "racketbsl/generated/RacketBsl/Module.hpp"
#include "racketbsl/validation/RacketBslValidator.hpp"

namespace racketbsl {

void install_core_module(RacketBslCoreServices& services) {
  racketbsl::generated::RacketBsl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace racketbsl
