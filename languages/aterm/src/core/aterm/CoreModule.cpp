// Installs the services of the aterm language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "aterm/CoreServices.hpp"
#include "aterm/generated/Aterm/Module.hpp"
#include "aterm/validation/AtermValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace aterm {

void install_core_module(AtermCoreServices& services) {
  aterm::generated::Aterm::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace aterm
