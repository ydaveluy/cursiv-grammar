// The services of the vba language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "vba/validation/VbaValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace vba {

struct VbaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct VbaCoreServices : cursiv::CoreServicesFor<VbaSharedCoreServices> {
  std::unique_ptr<const VbaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(VbaCoreServices& services);

}  // namespace vba
