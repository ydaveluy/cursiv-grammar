// Installs the services of the typescript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "typescript/CoreServices.hpp"
#include "typescript/generated/TypeScript/Module.hpp"
#include "typescript/validation/TypeScriptValidator.hpp"

namespace typescript {

void install_core_module(TypeScriptCoreServices& services) {
  typescript::generated::TypeScript::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace typescript
