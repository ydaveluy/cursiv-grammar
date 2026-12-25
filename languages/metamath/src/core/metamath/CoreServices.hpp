// The services of the metamath language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "metamath/validation/MetamathValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace metamath {

struct MetamathSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MetamathCoreServices
    : cursiv::CoreServicesFor<MetamathSharedCoreServices> {
  std::unique_ptr<const MetamathValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MetamathCoreServices& services);

}  // namespace metamath
