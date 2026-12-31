// Installs the services of the sdl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "sdl/CoreServices.hpp"
#include "sdl/generated/Sdl/Module.hpp"
#include "sdl/validation/SdlValidator.hpp"

namespace sdl {

void install_core_module(SdlCoreServices& services) {
  sdl::generated::Sdl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace sdl
