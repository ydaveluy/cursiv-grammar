// Installs the services of the golang language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "golang/CoreServices.hpp"
#include "golang/generated/Golang/Module.hpp"
#include "golang/validation/GolangValidator.hpp"

namespace golang {

void install_core_module(GolangCoreServices& services) {
  golang::generated::Golang::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace golang
