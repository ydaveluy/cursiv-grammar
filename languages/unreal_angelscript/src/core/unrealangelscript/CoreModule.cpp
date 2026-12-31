// Installs the services of the unrealangelscript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "unrealangelscript/CoreServices.hpp"
#include "unrealangelscript/generated/UnrealAngelscript/Module.hpp"
#include "unrealangelscript/validation/UnrealAngelscriptValidator.hpp"

namespace unrealangelscript {

void install_core_module(UnrealAngelscriptCoreServices& services) {
  unrealangelscript::generated::UnrealAngelscript::installGeneratedModule(
      services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace unrealangelscript
