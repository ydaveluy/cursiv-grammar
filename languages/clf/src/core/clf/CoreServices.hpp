// The services of the clf language.
#pragma once

#include <memory>

#include "clf/validation/ClfValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace clf {

struct ClfSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ClfCoreServices : cursiv::CoreServicesFor<ClfSharedCoreServices> {
  std::unique_ptr<const ClfValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ClfCoreServices& services);

}  // namespace clf
