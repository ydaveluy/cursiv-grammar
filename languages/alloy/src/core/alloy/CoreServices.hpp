// The services of the alloy language.
#pragma once

#include <memory>

#include "alloy/validation/AlloyValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace alloy {

struct AlloySharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AlloyCoreServices : cursiv::CoreServicesFor<AlloySharedCoreServices> {
  std::unique_ptr<const AlloyValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AlloyCoreServices& services);

}  // namespace alloy
