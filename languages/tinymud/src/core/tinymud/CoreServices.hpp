// The services of the tinymud language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "tinymud/validation/TinymudValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace tinymud {

struct TinymudSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TinymudCoreServices
    : cursiv::CoreServicesFor<TinymudSharedCoreServices> {
  std::unique_ptr<const TinymudValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TinymudCoreServices& services);

}  // namespace tinymud
