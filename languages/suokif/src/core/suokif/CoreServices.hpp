// The services of the suokif language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "suokif/validation/SuokifValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace suokif {

struct SuokifSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SuokifCoreServices : cursiv::CoreServicesFor<SuokifSharedCoreServices> {
  std::unique_ptr<const SuokifValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SuokifCoreServices& services);

}  // namespace suokif
