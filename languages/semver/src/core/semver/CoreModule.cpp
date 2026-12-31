// Installs the services of the semver language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "semver/CoreServices.hpp"
#include "semver/generated/Semver/Module.hpp"
#include "semver/validation/SemverValidator.hpp"

namespace semver {

void install_core_module(SemverCoreServices& services) {
  semver::generated::Semver::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace semver
