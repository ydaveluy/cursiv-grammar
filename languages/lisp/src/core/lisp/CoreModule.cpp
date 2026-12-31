// Installs the services of the lisp language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "lisp/CoreServices.hpp"
#include "lisp/generated/Lisp/Module.hpp"
#include "lisp/validation/LispValidator.hpp"

namespace lisp {

void install_core_module(LispCoreServices& services) {
  lisp::generated::Lisp::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace lisp
