// The services of the velocity language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "velocity/validation/VelocityValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace velocity {

struct VelocitySharedCoreServices : virtual cursiv::SharedCoreServices {};

struct VelocityCoreServices
    : cursiv::CoreServicesFor<VelocitySharedCoreServices> {
  std::unique_ptr<const VelocityValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(VelocityCoreServices& services);

}  // namespace velocity
