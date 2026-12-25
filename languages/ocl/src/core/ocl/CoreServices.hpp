// The services of the ocl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "ocl/validation/OclValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace ocl {

struct OclSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct OclCoreServices : cursiv::CoreServicesFor<OclSharedCoreServices> {
  std::unique_ptr<const OclValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(OclCoreServices& services);

}  // namespace ocl
