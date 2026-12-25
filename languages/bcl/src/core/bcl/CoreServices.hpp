// The services of the bcl language.
#pragma once

#include <memory>

#include "bcl/validation/BclValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace bcl {

struct BclSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct BclCoreServices : cursiv::CoreServicesFor<BclSharedCoreServices> {
  std::unique_ptr<const BclValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(BclCoreServices& services);

}  // namespace bcl
