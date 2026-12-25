// The services of the p language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "p/validation/PValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace p {

struct PSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PCoreServices : cursiv::CoreServicesFor<PSharedCoreServices> {
  std::unique_ptr<const PValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PCoreServices& services);

}  // namespace p
