// The services of the tnt language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "tnt/validation/TntValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace tnt {

struct TntSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TntCoreServices : cursiv::CoreServicesFor<TntSharedCoreServices> {
  std::unique_ptr<const TntValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TntCoreServices& services);

}  // namespace tnt
