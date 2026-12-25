// The services of the trapc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "trapc/validation/TrapcValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace trapc {

struct TrapcSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TrapcCoreServices : cursiv::CoreServicesFor<TrapcSharedCoreServices> {
  std::unique_ptr<const TrapcValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TrapcCoreServices& services);

}  // namespace trapc
