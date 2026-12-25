// The services of the tnsnames language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "tnsnames/validation/TnsnamesValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace tnsnames {

struct TnsnamesSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TnsnamesCoreServices
    : cursiv::CoreServicesFor<TnsnamesSharedCoreServices> {
  std::unique_ptr<const TnsnamesValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TnsnamesCoreServices& services);

}  // namespace tnsnames
