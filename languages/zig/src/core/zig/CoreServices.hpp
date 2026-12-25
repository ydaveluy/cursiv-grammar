// The services of the zig language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "zig/validation/ZigValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace zig {

struct ZigSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ZigCoreServices : cursiv::CoreServicesFor<ZigSharedCoreServices> {
  std::unique_ptr<const ZigValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ZigCoreServices& services);

}  // namespace zig
