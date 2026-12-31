// Installs the services of the idl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "idl/CoreServices.hpp"
#include "idl/generated/Idl/Module.hpp"
#include "idl/validation/IdlValidator.hpp"

namespace idl {

void install_core_module(IdlCoreServices& services) {
  idl::generated::Idl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace idl
