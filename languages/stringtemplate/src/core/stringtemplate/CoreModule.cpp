// Installs the services of the stringtemplate language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "stringtemplate/CoreServices.hpp"
#include "stringtemplate/generated/Stringtemplate/Module.hpp"
#include "stringtemplate/validation/StringtemplateValidator.hpp"

namespace stringtemplate {

void install_core_module(StringtemplateCoreServices& services) {
  stringtemplate::generated::Stringtemplate::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace stringtemplate
