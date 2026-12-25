// The services of the limbo language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "limbo/validation/LimboValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace limbo {

struct LimboSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LimboCoreServices : cursiv::CoreServicesFor<LimboSharedCoreServices> {
  std::unique_ptr<const LimboValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LimboCoreServices& services);

}  // namespace limbo
