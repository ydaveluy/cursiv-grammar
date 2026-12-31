// Installs the services of the iri language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "iri/CoreServices.hpp"
#include "iri/generated/Iri/Module.hpp"
#include "iri/validation/IriValidator.hpp"

namespace iri {

void install_core_module(IriCoreServices& services) {
  iri::generated::Iri::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace iri
