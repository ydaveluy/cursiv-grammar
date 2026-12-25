// The services of the properties language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "properties/validation/PropertiesValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace properties {

struct PropertiesSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PropertiesCoreServices
    : cursiv::CoreServicesFor<PropertiesSharedCoreServices> {
  std::unique_ptr<const PropertiesValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PropertiesCoreServices& services);

}  // namespace properties
