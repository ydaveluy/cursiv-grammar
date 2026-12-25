// The services of the awk language.
#pragma once

#include <memory>

#include "awk/validation/AwkValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace awk {

struct AwkSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AwkCoreServices : cursiv::CoreServicesFor<AwkSharedCoreServices> {
  std::unique_ptr<const AwkValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AwkCoreServices& services);

}  // namespace awk
