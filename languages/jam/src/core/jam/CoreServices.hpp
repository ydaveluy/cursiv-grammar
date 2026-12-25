// The services of the jam language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "jam/validation/JamValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace jam {

struct JamSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct JamCoreServices : cursiv::CoreServicesFor<JamSharedCoreServices> {
  std::unique_ptr<const JamValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(JamCoreServices& services);

}  // namespace jam
