// Installs the services of the qif language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "qif/CoreServices.hpp"
#include "qif/generated/Qif/Module.hpp"
#include "qif/validation/QifValidator.hpp"

namespace qif {

void install_core_module(QifCoreServices& services) {
  qif::generated::Qif::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace qif
