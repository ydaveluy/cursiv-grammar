// The services of the pdn language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pdn/validation/PdnValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pdn {

struct PdnSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PdnCoreServices : cursiv::CoreServicesFor<PdnSharedCoreServices> {
  std::unique_ptr<const PdnValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PdnCoreServices& services);

}  // namespace pdn
