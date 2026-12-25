// The services of the pascal language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pascal/validation/PascalValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pascal {

struct PascalSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PascalCoreServices : cursiv::CoreServicesFor<PascalSharedCoreServices> {
  std::unique_ptr<const PascalValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PascalCoreServices& services);

}  // namespace pascal
