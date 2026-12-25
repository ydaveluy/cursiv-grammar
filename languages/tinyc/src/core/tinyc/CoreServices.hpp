// The services of the tinyc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "tinyc/validation/TinycValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace tinyc {

struct TinycSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TinycCoreServices : cursiv::CoreServicesFor<TinycSharedCoreServices> {
  std::unique_ptr<const TinycValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TinycCoreServices& services);

}  // namespace tinyc
