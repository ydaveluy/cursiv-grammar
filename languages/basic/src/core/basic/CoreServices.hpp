// The services of the basic language.
#pragma once

#include <memory>

#include "basic/validation/BasicValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace basic {

struct BasicSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct BasicCoreServices : cursiv::CoreServicesFor<BasicSharedCoreServices> {
  std::unique_ptr<const BasicValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(BasicCoreServices& services);

}  // namespace basic
