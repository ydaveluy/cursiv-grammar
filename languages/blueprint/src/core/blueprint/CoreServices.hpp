// The services of the blueprint language.
#pragma once

#include <memory>

#include "blueprint/validation/BlueprintValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace blueprint {

struct BlueprintSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct BlueprintCoreServices
    : cursiv::CoreServicesFor<BlueprintSharedCoreServices> {
  std::unique_ptr<const BlueprintValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(BlueprintCoreServices& services);

}  // namespace blueprint
