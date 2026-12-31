// Installs the services of the matlab language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "matlab/CoreServices.hpp"
#include "matlab/generated/Matlab/Module.hpp"
#include "matlab/validation/MatlabValidator.hpp"

namespace matlab {

void install_core_module(MatlabCoreServices& services) {
  matlab::generated::Matlab::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace matlab
