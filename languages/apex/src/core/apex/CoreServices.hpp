// The services of the apex language.
#pragma once

#include <memory>

#include "apex/validation/ApexValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace apex {

struct ApexSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ApexCoreServices : cursiv::CoreServicesFor<ApexSharedCoreServices> {
  std::unique_ptr<const ApexValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ApexCoreServices& services);

}  // namespace apex
