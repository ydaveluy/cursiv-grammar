// The services of the wren language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "wren/validation/WrenValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace wren {

struct WrenSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct WrenCoreServices : cursiv::CoreServicesFor<WrenSharedCoreServices> {
  std::unique_ptr<const WrenValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(WrenCoreServices& services);

}  // namespace wren
