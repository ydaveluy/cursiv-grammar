// The services of the tl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "tl/validation/TlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace tl {

struct TlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TlCoreServices : cursiv::CoreServicesFor<TlSharedCoreServices> {
  std::unique_ptr<const TlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TlCoreServices& services);

}  // namespace tl
