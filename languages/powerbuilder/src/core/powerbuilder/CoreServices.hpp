// The services of the powerbuilder language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "powerbuilder/validation/PowerbuilderValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace powerbuilder {

struct PowerbuilderSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PowerbuilderCoreServices
    : cursiv::CoreServicesFor<PowerbuilderSharedCoreServices> {
  std::unique_ptr<const PowerbuilderValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PowerbuilderCoreServices& services);

}  // namespace powerbuilder
