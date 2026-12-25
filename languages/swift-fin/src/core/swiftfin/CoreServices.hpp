// The services of the swiftfin language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "swiftfin/validation/SwiftFinValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace swiftfin {

struct SwiftFinSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SwiftFinCoreServices
    : cursiv::CoreServicesFor<SwiftFinSharedCoreServices> {
  std::unique_ptr<const SwiftFinValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SwiftFinCoreServices& services);

}  // namespace swiftfin
