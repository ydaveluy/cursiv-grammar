// The services of the cayenne language.
#pragma once

#include <memory>

#include "cayenne/validation/CayenneValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace cayenne {

struct CayenneSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CayenneCoreServices
    : cursiv::CoreServicesFor<CayenneSharedCoreServices> {
  std::unique_ptr<const CayenneValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CayenneCoreServices& services);

}  // namespace cayenne
