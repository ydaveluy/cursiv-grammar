// The services of the alpaca language.
#pragma once

#include <memory>

#include "alpaca/validation/AlpacaValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace alpaca {

struct AlpacaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AlpacaCoreServices : cursiv::CoreServicesFor<AlpacaSharedCoreServices> {
  std::unique_ptr<const AlpacaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AlpacaCoreServices& services);

}  // namespace alpaca
