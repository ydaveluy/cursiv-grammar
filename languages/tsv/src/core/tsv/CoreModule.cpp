// Installs the services of the tsv language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "tsv/CoreServices.hpp"
#include "tsv/generated/Tsv/Module.hpp"
#include "tsv/validation/TsvValidator.hpp"

namespace tsv {

void install_core_module(TsvCoreServices& services) {
  tsv::generated::Tsv::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace tsv
