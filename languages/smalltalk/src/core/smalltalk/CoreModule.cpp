// Installs the services of the smalltalk language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "smalltalk/CoreServices.hpp"
#include "smalltalk/generated/Smalltalk/Module.hpp"
#include "smalltalk/validation/SmalltalkValidator.hpp"

namespace smalltalk {

void install_core_module(SmalltalkCoreServices& services) {
  smalltalk::generated::Smalltalk::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace smalltalk
