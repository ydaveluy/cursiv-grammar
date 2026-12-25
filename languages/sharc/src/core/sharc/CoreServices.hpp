// The services of the sharc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "sharc/validation/SharcValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace sharc {

struct SharcSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SharcCoreServices : cursiv::CoreServicesFor<SharcSharedCoreServices> {
  std::unique_ptr<const SharcValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SharcCoreServices& services);

}  // namespace sharc
