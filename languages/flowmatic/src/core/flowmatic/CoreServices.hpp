// The services of the flowmatic language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "flowmatic/validation/FlowmaticValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace flowmatic {

struct FlowmaticSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct FlowmaticCoreServices
    : cursiv::CoreServicesFor<FlowmaticSharedCoreServices> {
  std::unique_ptr<const FlowmaticValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(FlowmaticCoreServices& services);

}  // namespace flowmatic
