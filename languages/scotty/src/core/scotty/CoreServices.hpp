// The services of the scotty language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "scotty/validation/ScottyValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace scotty {

struct ScottySharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ScottyCoreServices : cursiv::CoreServicesFor<ScottySharedCoreServices> {
  std::unique_ptr<const ScottyValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ScottyCoreServices& services);

}  // namespace scotty
