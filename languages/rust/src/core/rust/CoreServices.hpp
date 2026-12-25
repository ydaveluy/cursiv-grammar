// The services of the rust language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "rust/validation/RustValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace rust {

struct RustSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RustCoreServices : cursiv::CoreServicesFor<RustSharedCoreServices> {
  std::unique_ptr<const RustValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RustCoreServices& services);

}  // namespace rust
