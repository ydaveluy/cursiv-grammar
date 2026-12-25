// The services of the wat language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "wat/validation/WatValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace wat {

struct WatSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct WatCoreServices : cursiv::CoreServicesFor<WatSharedCoreServices> {
  std::unique_ptr<const WatValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(WatCoreServices& services);

}  // namespace wat
