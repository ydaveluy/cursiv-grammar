// The services of the dot language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "dot/validation/DotValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace dot {

struct DotSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct DotCoreServices : cursiv::CoreServicesFor<DotSharedCoreServices> {
  std::unique_ptr<const DotValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(DotCoreServices& services);

}  // namespace dot
