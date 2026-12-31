// Installs the services of the guitartab language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "guitartab/CoreServices.hpp"
#include "guitartab/generated/Guitartab/Module.hpp"
#include "guitartab/validation/GuitartabValidator.hpp"

namespace guitartab {

void install_core_module(GuitartabCoreServices& services) {
  guitartab::generated::Guitartab::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace guitartab
