// The services of the swift language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "swift/validation/SwiftValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace swift {

struct SwiftSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SwiftCoreServices : cursiv::CoreServicesFor<SwiftSharedCoreServices> {
  std::unique_ptr<const SwiftValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SwiftCoreServices& services);

}  // namespace swift
