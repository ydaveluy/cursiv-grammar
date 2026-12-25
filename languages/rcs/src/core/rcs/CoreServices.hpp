// The services of the rcs language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "rcs/validation/RcsValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace rcs {

struct RcsSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RcsCoreServices : cursiv::CoreServicesFor<RcsSharedCoreServices> {
  std::unique_ptr<const RcsValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RcsCoreServices& services);

}  // namespace rcs
