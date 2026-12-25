// The services of the informix language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "informix/validation/InformixValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace informix {

struct InformixSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct InformixCoreServices
    : cursiv::CoreServicesFor<InformixSharedCoreServices> {
  std::unique_ptr<const InformixValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(InformixCoreServices& services);

}  // namespace informix
