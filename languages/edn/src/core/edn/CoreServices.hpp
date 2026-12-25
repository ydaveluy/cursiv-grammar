// The services of the edn language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "edn/validation/EdnValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace edn {

struct EdnSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct EdnCoreServices : cursiv::CoreServicesFor<EdnSharedCoreServices> {
  std::unique_ptr<const EdnValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(EdnCoreServices& services);

}  // namespace edn
