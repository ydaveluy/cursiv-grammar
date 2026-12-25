// The services of the pmmn language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pmmn/validation/PmmnValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pmmn {

struct PmmnSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PmmnCoreServices : cursiv::CoreServicesFor<PmmnSharedCoreServices> {
  std::unique_ptr<const PmmnValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PmmnCoreServices& services);

}  // namespace pmmn
