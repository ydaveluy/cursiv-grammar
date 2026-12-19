// Installs the services of the lua language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "lua/CoreServices.hpp"
#include "lua/generated/Lua/Module.hpp"
#include "lua/validation/LuaValidator.hpp"

namespace lua {

void install_core_module(LuaCoreServices& services) {
  lua::generated::Lua::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace lua
