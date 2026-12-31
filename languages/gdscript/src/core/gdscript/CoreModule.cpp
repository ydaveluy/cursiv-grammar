// Installs the services of the gdscript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "gdscript/CoreServices.hpp"
#include "gdscript/generated/Gdscript/Module.hpp"
#include "gdscript/validation/GdscriptValidator.hpp"

namespace gdscript {

void install_core_module(GdscriptCoreServices& services) {
  gdscript::generated::Gdscript::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace gdscript
