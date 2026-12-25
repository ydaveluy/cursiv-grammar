// The services of the r language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "r/validation/RValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace r {

struct RSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RCoreServices : cursiv::CoreServicesFor<RSharedCoreServices> {
  std::unique_ptr<const RValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RCoreServices& services);

}  // namespace r
