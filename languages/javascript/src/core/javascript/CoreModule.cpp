// Installs the services of the javascript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "javascript/CoreServices.hpp"
#include "javascript/generated/JavaScript/Module.hpp"
#include "javascript/validation/JavaScriptValidator.hpp"

namespace javascript {

void install_core_module(JavaScriptCoreServices& services) {
  javascript::generated::JavaScript::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace javascript
