// The services of the turtledoc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "turtledoc/validation/TurtleDocValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace turtledoc {

struct TurtleDocSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TurtleDocCoreServices
    : cursiv::CoreServicesFor<TurtleDocSharedCoreServices> {
  std::unique_ptr<const TurtleDocValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TurtleDocCoreServices& services);

}  // namespace turtledoc
