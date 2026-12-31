// Installs the services of the cmake language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cmake/CoreServices.hpp"
#include "cmake/generated/Cmake/Module.hpp"
#include "cmake/validation/CmakeValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace cmake {

void install_core_module(CmakeCoreServices& services) {
  cmake::generated::Cmake::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace cmake
