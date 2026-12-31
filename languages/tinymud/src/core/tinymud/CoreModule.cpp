// Installs the services of the tinymud language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "tinymud/CoreServices.hpp"
#include "tinymud/generated/Tinymud/Module.hpp"
#include "tinymud/validation/TinymudValidator.hpp"

namespace tinymud {

void install_core_module(TinymudCoreServices& services) {
  tinymud::generated::Tinymud::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace tinymud
