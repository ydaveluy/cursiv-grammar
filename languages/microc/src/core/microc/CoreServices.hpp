// The services of the microc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "microc/validation/MicrocValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace microc {

struct MicrocSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MicrocCoreServices : cursiv::CoreServicesFor<MicrocSharedCoreServices> {
  std::unique_ptr<const MicrocValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MicrocCoreServices& services);

}  // namespace microc
