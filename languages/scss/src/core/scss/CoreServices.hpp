// The services of the scss language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "scss/validation/ScssValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace scss {

struct ScssSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ScssCoreServices : cursiv::CoreServicesFor<ScssSharedCoreServices> {
  std::unique_ptr<const ScssValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ScssCoreServices& services);

}  // namespace scss
