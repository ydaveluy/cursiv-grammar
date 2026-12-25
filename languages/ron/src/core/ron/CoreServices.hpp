// The services of the ron language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "ron/validation/RonValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace ron {

struct RonSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RonCoreServices : cursiv::CoreServicesFor<RonSharedCoreServices> {
  std::unique_ptr<const RonValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RonCoreServices& services);

}  // namespace ron
