// The services of the wkt language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "wkt/validation/WktValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace wkt {

struct WktSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct WktCoreServices : cursiv::CoreServicesFor<WktSharedCoreServices> {
  std::unique_ptr<const WktValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(WktCoreServices& services);

}  // namespace wkt
