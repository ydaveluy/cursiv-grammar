// Installs the services of the gml language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "gml/CoreServices.hpp"
#include "gml/generated/Gml/Module.hpp"
#include "gml/validation/GmlValidator.hpp"

namespace gml {

void install_core_module(GmlCoreServices& services) {
  gml::generated::Gml::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace gml
