// The services of the callable language.
#pragma once

#include <memory>

#include "callable/validation/CallableValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace callable {

struct CallableSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CallableCoreServices
    : cursiv::CoreServicesFor<CallableSharedCoreServices> {
  std::unique_ptr<const CallableValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CallableCoreServices& services);

}  // namespace callable
