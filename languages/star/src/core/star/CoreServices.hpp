// The services of the star language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "star/validation/StarValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace star {

struct StarSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct StarCoreServices : cursiv::CoreServicesFor<StarSharedCoreServices> {
  std::unique_ptr<const StarValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(StarCoreServices& services);

}  // namespace star
