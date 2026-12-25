// The services of the teal language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "teal/validation/TealValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace teal {

struct TealSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TealCoreServices : cursiv::CoreServicesFor<TealSharedCoreServices> {
  std::unique_ptr<const TealValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TealCoreServices& services);

}  // namespace teal
