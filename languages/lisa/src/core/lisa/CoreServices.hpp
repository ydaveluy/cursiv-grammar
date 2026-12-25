// The services of the lisa language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "lisa/validation/LisaValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace lisa {

struct LisaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LisaCoreServices : cursiv::CoreServicesFor<LisaSharedCoreServices> {
  std::unique_ptr<const LisaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LisaCoreServices& services);

}  // namespace lisa
