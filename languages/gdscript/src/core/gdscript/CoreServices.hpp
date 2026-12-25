// The services of the gdscript language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "gdscript/validation/GdscriptValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace gdscript {

struct GdscriptSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct GdscriptCoreServices
    : cursiv::CoreServicesFor<GdscriptSharedCoreServices> {
  std::unique_ptr<const GdscriptValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(GdscriptCoreServices& services);

}  // namespace gdscript
