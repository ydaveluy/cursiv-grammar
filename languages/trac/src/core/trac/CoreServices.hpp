// The services of the trac language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "trac/validation/TracValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace trac {

struct TracSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TracCoreServices : cursiv::CoreServicesFor<TracSharedCoreServices> {
  std::unique_ptr<const TracValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TracCoreServices& services);

}  // namespace trac
