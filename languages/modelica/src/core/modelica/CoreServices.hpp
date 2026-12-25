// The services of the modelica language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "modelica/validation/ModelicaValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace modelica {

struct ModelicaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ModelicaCoreServices
    : cursiv::CoreServicesFor<ModelicaSharedCoreServices> {
  std::unique_ptr<const ModelicaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ModelicaCoreServices& services);

}  // namespace modelica
