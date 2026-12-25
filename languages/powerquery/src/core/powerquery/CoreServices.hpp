// The services of the powerquery language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "powerquery/validation/PowerqueryValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace powerquery {

struct PowerquerySharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PowerqueryCoreServices
    : cursiv::CoreServicesFor<PowerquerySharedCoreServices> {
  std::unique_ptr<const PowerqueryValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PowerqueryCoreServices& services);

}  // namespace powerquery
