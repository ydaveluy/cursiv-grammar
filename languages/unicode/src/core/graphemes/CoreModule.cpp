// Installs the services of the graphemes language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "graphemes/CoreServices.hpp"
#include "graphemes/generated/Graphemes/Module.hpp"
#include "graphemes/validation/GraphemesValidator.hpp"

namespace graphemes {

void install_core_module(GraphemesCoreServices& services) {
  graphemes::generated::Graphemes::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace graphemes
