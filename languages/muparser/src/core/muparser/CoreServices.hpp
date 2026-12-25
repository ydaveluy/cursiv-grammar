// The services of the muparser language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "muparser/validation/MuparserValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace muparser {

struct MuparserSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MuparserCoreServices
    : cursiv::CoreServicesFor<MuparserSharedCoreServices> {
  std::unique_ptr<const MuparserValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MuparserCoreServices& services);

}  // namespace muparser
