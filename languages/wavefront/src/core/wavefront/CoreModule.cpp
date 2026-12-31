// Installs the services of the wavefront language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "wavefront/CoreServices.hpp"
#include "wavefront/generated/Wavefront/Module.hpp"
#include "wavefront/validation/WavefrontValidator.hpp"

namespace wavefront {

void install_core_module(WavefrontCoreServices& services) {
  wavefront::generated::Wavefront::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace wavefront
