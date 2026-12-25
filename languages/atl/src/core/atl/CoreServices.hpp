// The services of the atl language.
#pragma once

#include <memory>

#include "atl/validation/AtlValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace atl {

struct AtlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AtlCoreServices : cursiv::CoreServicesFor<AtlSharedCoreServices> {
  std::unique_ptr<const AtlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AtlCoreServices& services);

}  // namespace atl
