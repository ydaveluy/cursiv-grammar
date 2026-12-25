// The services of the focal language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "focal/validation/FocalValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace focal {

struct FocalSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct FocalCoreServices : cursiv::CoreServicesFor<FocalSharedCoreServices> {
  std::unique_ptr<const FocalValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(FocalCoreServices& services);

}  // namespace focal
