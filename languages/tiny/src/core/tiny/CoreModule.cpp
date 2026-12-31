// Installs the services of the tiny language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "tiny/CoreServices.hpp"
#include "tiny/generated/Tiny/Module.hpp"
#include "tiny/validation/TinyValidator.hpp"

namespace tiny {

void install_core_module(TinyCoreServices& services) {
  tiny::generated::Tiny::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace tiny
