// The services of the ply language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "ply/validation/PlyValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace ply {

struct PlySharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PlyCoreServices : cursiv::CoreServicesFor<PlySharedCoreServices> {
  std::unique_ptr<const PlyValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PlyCoreServices& services);

}  // namespace ply
