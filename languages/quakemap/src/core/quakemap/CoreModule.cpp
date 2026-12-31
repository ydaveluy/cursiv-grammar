// Installs the services of the quakemap language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "quakemap/CoreServices.hpp"
#include "quakemap/generated/Quakemap/Module.hpp"
#include "quakemap/validation/QuakemapValidator.hpp"

namespace quakemap {

void install_core_module(QuakemapCoreServices& services) {
  quakemap::generated::Quakemap::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace quakemap
