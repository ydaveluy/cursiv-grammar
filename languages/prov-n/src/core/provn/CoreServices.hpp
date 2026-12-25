// The services of the provn language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "provn/validation/ProvNValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace provn {

struct ProvNSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ProvNCoreServices : cursiv::CoreServicesFor<ProvNSharedCoreServices> {
  std::unique_ptr<const ProvNValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ProvNCoreServices& services);

}  // namespace provn
