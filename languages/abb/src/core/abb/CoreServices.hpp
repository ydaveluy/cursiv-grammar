// The services of the abb language.
#pragma once

#include <memory>

#include "abb/validation/AbbValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace abb {

struct AbbSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AbbCoreServices : cursiv::CoreServicesFor<AbbSharedCoreServices> {
  std::unique_ptr<const AbbValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AbbCoreServices& services);

}  // namespace abb
