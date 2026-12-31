// Installs the services of the ply language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "ply/CoreServices.hpp"
#include "ply/generated/Ply/Module.hpp"
#include "ply/validation/PlyValidator.hpp"

namespace ply {

void install_core_module(PlyCoreServices& services) {
  ply::generated::Ply::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace ply
