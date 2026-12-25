// The services of the parkingsign language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "parkingsign/validation/ParkingsignValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace parkingsign {

struct ParkingsignSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ParkingsignCoreServices
    : cursiv::CoreServicesFor<ParkingsignSharedCoreServices> {
  std::unique_ptr<const ParkingsignValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ParkingsignCoreServices& services);

}  // namespace parkingsign
