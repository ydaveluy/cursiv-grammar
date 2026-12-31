// Installs the services of the tinyosnesc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "tinyosnesc/CoreServices.hpp"
#include "tinyosnesc/generated/TinyosNesc/Module.hpp"
#include "tinyosnesc/validation/TinyosNescValidator.hpp"

namespace tinyosnesc {

void install_core_module(TinyosNescCoreServices& services) {
  tinyosnesc::generated::TinyosNesc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace tinyosnesc
