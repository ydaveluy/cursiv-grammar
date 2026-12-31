// Installs the services of the xsdregex language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "xsdregex/CoreServices.hpp"
#include "xsdregex/generated/XsdRegex/Module.hpp"
#include "xsdregex/validation/XsdRegexValidator.hpp"

namespace xsdregex {

void install_core_module(XsdRegexCoreServices& services) {
  xsdregex::generated::XsdRegex::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace xsdregex
