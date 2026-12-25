// The services of the kirikiritjs language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "kirikiritjs/validation/KirikiriTjsValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace kirikiritjs {

struct KirikiriTjsSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct KirikiriTjsCoreServices
    : cursiv::CoreServicesFor<KirikiriTjsSharedCoreServices> {
  std::unique_ptr<const KirikiriTjsValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(KirikiriTjsCoreServices& services);

}  // namespace kirikiritjs
