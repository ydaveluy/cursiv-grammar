// The services of the wln language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "wln/validation/WlnValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace wln {

struct WlnSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct WlnCoreServices : cursiv::CoreServicesFor<WlnSharedCoreServices> {
  std::unique_ptr<const WlnValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(WlnCoreServices& services);

}  // namespace wln
