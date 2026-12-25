// The services of the ada language.
#pragma once

#include <memory>

#include "ada/validation/AdaValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace ada {

struct AdaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AdaCoreServices : cursiv::CoreServicesFor<AdaSharedCoreServices> {
  std::unique_ptr<const AdaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AdaCoreServices& services);

}  // namespace ada
