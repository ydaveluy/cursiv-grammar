// The services of the lua language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "lua/validation/LuaValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace lua {

struct LuaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LuaCoreServices : cursiv::CoreServicesFor<LuaSharedCoreServices> {
  std::unique_ptr<const LuaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LuaCoreServices& services);

}  // namespace lua
