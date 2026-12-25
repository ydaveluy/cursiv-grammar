// The services of the v language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "v/validation/VValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace v {

struct VSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct VCoreServices : cursiv::CoreServicesFor<VSharedCoreServices> {
  std::unique_ptr<const VValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(VCoreServices& services);

}  // namespace v
