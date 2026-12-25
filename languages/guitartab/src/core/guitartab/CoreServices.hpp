// The services of the guitartab language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "guitartab/validation/GuitartabValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace guitartab {

struct GuitartabSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct GuitartabCoreServices
    : cursiv::CoreServicesFor<GuitartabSharedCoreServices> {
  std::unique_ptr<const GuitartabValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(GuitartabCoreServices& services);

}  // namespace guitartab
