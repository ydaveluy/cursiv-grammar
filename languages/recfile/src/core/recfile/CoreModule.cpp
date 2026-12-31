// Installs the services of the recfile language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "recfile/CoreServices.hpp"
#include "recfile/generated/Recfile/Module.hpp"
#include "recfile/validation/RecfileValidator.hpp"

namespace recfile {

void install_core_module(RecfileCoreServices& services) {
  recfile::generated::Recfile::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace recfile
