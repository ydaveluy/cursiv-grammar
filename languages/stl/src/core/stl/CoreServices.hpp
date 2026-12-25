// The services of the stl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "stl/validation/StlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace stl {

struct StlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct StlCoreServices : cursiv::CoreServicesFor<StlSharedCoreServices> {
  std::unique_ptr<const StlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(StlCoreServices& services);

}  // namespace stl
