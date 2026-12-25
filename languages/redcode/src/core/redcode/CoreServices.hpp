// The services of the redcode language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "redcode/validation/RedcodeValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace redcode {

struct RedcodeSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RedcodeCoreServices
    : cursiv::CoreServicesFor<RedcodeSharedCoreServices> {
  std::unique_ptr<const RedcodeValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RedcodeCoreServices& services);

}  // namespace redcode
