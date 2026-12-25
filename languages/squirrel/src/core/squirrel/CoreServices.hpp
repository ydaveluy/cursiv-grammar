// The services of the squirrel language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "squirrel/validation/SquirrelValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace squirrel {

struct SquirrelSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SquirrelCoreServices
    : cursiv::CoreServicesFor<SquirrelSharedCoreServices> {
  std::unique_ptr<const SquirrelValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SquirrelCoreServices& services);

}  // namespace squirrel
