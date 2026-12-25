// The services of the vaxscan language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "vaxscan/validation/VaxscanValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace vaxscan {

struct VaxscanSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct VaxscanCoreServices
    : cursiv::CoreServicesFor<VaxscanSharedCoreServices> {
  std::unique_ptr<const VaxscanValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(VaxscanCoreServices& services);

}  // namespace vaxscan
