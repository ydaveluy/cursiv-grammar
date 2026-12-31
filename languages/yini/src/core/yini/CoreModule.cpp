// Installs the services of the yini language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "yini/CoreServices.hpp"
#include "yini/generated/Yini/Module.hpp"
#include "yini/validation/YiniValidator.hpp"

namespace yini {

void install_core_module(YiniCoreServices& services) {
  yini::generated::Yini::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace yini
