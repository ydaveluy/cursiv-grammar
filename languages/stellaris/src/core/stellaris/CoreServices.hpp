// The services of the stellaris language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "stellaris/validation/StellarisValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace stellaris {

struct StellarisSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct StellarisCoreServices
    : cursiv::CoreServicesFor<StellarisSharedCoreServices> {
  std::unique_ptr<const StellarisValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(StellarisCoreServices& services);

}  // namespace stellaris
