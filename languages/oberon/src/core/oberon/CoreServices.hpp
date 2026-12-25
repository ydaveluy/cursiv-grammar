// The services of the oberon language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "oberon/validation/OberonValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace oberon {

struct OberonSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct OberonCoreServices : cursiv::CoreServicesFor<OberonSharedCoreServices> {
  std::unique_ptr<const OberonValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(OberonCoreServices& services);

}  // namespace oberon
