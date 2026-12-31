// Installs the services of the xml language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "xml/CoreServices.hpp"
#include "xml/generated/Xml/Module.hpp"
#include "xml/validation/XmlValidator.hpp"

namespace xml {

void install_core_module(XmlCoreServices& services) {
  xml::generated::Xml::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace xml
