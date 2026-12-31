// Installs the services of the aspectj language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "aspectj/CoreServices.hpp"
#include "aspectj/generated/Aspectj/Module.hpp"
#include "aspectj/validation/AspectjValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace aspectj {

void install_core_module(AspectjCoreServices& services) {
  aspectj::generated::Aspectj::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace aspectj
