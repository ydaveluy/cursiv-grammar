// Installs the services of the ocl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "ocl/CoreServices.hpp"
#include "ocl/generated/Ocl/Module.hpp"
#include "ocl/validation/OclValidator.hpp"

namespace ocl {

void install_core_module(OclCoreServices& services) {
  ocl::generated::Ocl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace ocl
