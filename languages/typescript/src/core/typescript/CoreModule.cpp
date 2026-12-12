// Installs the services of the typescript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "typescript/CoreServices.hpp"
#include "typescript/validation/TypeScriptValidator.hpp"
#include "typescript/generated/TypeScript/Module.hpp"

namespace typescript {

void install_core_module(TypeScriptCoreServices& services) {
  typescript::generated::TypeScript::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace typescript
