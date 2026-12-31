// Installs the services of the mumps language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "mumps/CoreServices.hpp"
#include "mumps/generated/Mumps/Module.hpp"
#include "mumps/validation/MumpsValidator.hpp"

namespace mumps {

void install_core_module(MumpsCoreServices& services) {
  mumps::generated::Mumps::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace mumps
