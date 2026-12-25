// The services of the ttm language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "ttm/validation/TtmValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace ttm {

struct TtmSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TtmCoreServices : cursiv::CoreServicesFor<TtmSharedCoreServices> {
  std::unique_ptr<const TtmValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TtmCoreServices& services);

}  // namespace ttm
