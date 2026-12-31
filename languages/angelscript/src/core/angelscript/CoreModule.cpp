// Installs the services of the angelscript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "angelscript/CoreServices.hpp"
#include "angelscript/generated/Angelscript/Module.hpp"
#include "angelscript/validation/AngelscriptValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace angelscript {

void install_core_module(AngelscriptCoreServices& services) {
  angelscript::generated::Angelscript::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace angelscript
