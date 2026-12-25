// The services of the tiny language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "tiny/validation/TinyValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace tiny {

struct TinySharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TinyCoreServices : cursiv::CoreServicesFor<TinySharedCoreServices> {
  std::unique_ptr<const TinyValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TinyCoreServices& services);

}  // namespace tiny
