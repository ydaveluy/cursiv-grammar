// Installs the services of the lua language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "lua/CoreServices.hpp"
#include "lua/generated/Lua/Module.hpp"
#include "lua/validation/LuaValidator.hpp"

namespace lua {

void install_core_module(LuaCoreServices& services) {
  lua::generated::Lua::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace lua
