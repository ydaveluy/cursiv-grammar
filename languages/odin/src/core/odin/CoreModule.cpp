// Installs the services of the odin language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "odin/CoreServices.hpp"
#include "odin/generated/Odin/Module.hpp"
#include "odin/validation/OdinValidator.hpp"

namespace odin {

void install_core_module(OdinCoreServices& services) {
  odin::generated::Odin::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace odin
