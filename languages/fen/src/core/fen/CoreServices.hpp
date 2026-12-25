// The services of the fen language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "fen/validation/FenValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace fen {

struct FenSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct FenCoreServices : cursiv::CoreServicesFor<FenSharedCoreServices> {
  std::unique_ptr<const FenValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(FenCoreServices& services);

}  // namespace fen
