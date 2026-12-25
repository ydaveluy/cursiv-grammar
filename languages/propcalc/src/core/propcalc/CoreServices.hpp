// The services of the propcalc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "propcalc/validation/PropcalcValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace propcalc {

struct PropcalcSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PropcalcCoreServices
    : cursiv::CoreServicesFor<PropcalcSharedCoreServices> {
  std::unique_ptr<const PropcalcValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PropcalcCoreServices& services);

}  // namespace propcalc
