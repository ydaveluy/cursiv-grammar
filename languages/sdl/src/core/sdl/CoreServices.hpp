// The services of the sdl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "sdl/validation/SdlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace sdl {

struct SdlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SdlCoreServices : cursiv::CoreServicesFor<SdlSharedCoreServices> {
  std::unique_ptr<const SdlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SdlCoreServices& services);

}  // namespace sdl
