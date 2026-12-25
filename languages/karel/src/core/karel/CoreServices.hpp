// The services of the karel language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "karel/validation/KarelValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace karel {

struct KarelSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct KarelCoreServices : cursiv::CoreServicesFor<KarelSharedCoreServices> {
  std::unique_ptr<const KarelValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(KarelCoreServices& services);

}  // namespace karel
