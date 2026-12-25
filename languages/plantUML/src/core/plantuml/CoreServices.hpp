// The services of the plantuml language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "plantuml/validation/PlantUMLValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace plantuml {

struct PlantUMLSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PlantUMLCoreServices
    : cursiv::CoreServicesFor<PlantUMLSharedCoreServices> {
  std::unique_ptr<const PlantUMLValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PlantUMLCoreServices& services);

}  // namespace plantuml
