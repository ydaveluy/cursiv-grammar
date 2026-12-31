// Installs the services of the istc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "istc/CoreServices.hpp"
#include "istc/generated/Istc/Module.hpp"
#include "istc/validation/IstcValidator.hpp"

namespace istc {

void install_core_module(IstcCoreServices& services) {
  istc::generated::Istc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace istc
