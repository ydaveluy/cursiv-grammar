// The services of the golang language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "golang/validation/GolangValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace golang {

struct GolangSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct GolangCoreServices : cursiv::CoreServicesFor<GolangSharedCoreServices> {
  std::unique_ptr<const GolangValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(GolangCoreServices& services);

}  // namespace golang
