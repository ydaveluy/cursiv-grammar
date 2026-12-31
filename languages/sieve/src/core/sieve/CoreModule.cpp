// Installs the services of the sieve language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "sieve/CoreServices.hpp"
#include "sieve/generated/Sieve/Module.hpp"
#include "sieve/validation/SieveValidator.hpp"

namespace sieve {

void install_core_module(SieveCoreServices& services) {
  sieve::generated::Sieve::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace sieve
