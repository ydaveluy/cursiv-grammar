// The services of the guido language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "guido/validation/GuidoValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace guido {

struct GuidoSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct GuidoCoreServices : cursiv::CoreServicesFor<GuidoSharedCoreServices> {
  std::unique_ptr<const GuidoValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(GuidoCoreServices& services);

}  // namespace guido
