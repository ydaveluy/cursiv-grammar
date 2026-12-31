// Installs the services of the clu language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "clu/CoreServices.hpp"
#include "clu/generated/Clu/Module.hpp"
#include "clu/validation/CluValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace clu {

void install_core_module(CluCoreServices& services) {
  clu::generated::Clu::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace clu
