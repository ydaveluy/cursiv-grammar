// The services of the apt language.
#pragma once

#include <memory>

#include "apt/validation/AptValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace apt {

struct AptSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AptCoreServices : cursiv::CoreServicesFor<AptSharedCoreServices> {
  std::unique_ptr<const AptValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AptCoreServices& services);

}  // namespace apt
