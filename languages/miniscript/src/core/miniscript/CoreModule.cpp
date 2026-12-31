// Installs the services of the miniscript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "miniscript/CoreServices.hpp"
#include "miniscript/generated/Miniscript/Module.hpp"
#include "miniscript/validation/MiniscriptValidator.hpp"

namespace miniscript {

void install_core_module(MiniscriptCoreServices& services) {
  miniscript::generated::Miniscript::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace miniscript
