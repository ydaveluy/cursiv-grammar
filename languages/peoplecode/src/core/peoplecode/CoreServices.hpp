// The services of the peoplecode language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "peoplecode/validation/PeoplecodeValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace peoplecode {

struct PeoplecodeSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PeoplecodeCoreServices
    : cursiv::CoreServicesFor<PeoplecodeSharedCoreServices> {
  std::unique_ptr<const PeoplecodeValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PeoplecodeCoreServices& services);

}  // namespace peoplecode
