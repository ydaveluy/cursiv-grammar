// The services of the pike language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pike/validation/PikeValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pike {

struct PikeSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PikeCoreServices : cursiv::CoreServicesFor<PikeSharedCoreServices> {
  std::unique_ptr<const PikeValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PikeCoreServices& services);

}  // namespace pike
