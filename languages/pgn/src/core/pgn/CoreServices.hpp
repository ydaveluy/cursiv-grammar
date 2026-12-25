// The services of the pgn language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pgn/validation/PgnValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pgn {

struct PgnSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PgnCoreServices : cursiv::CoreServicesFor<PgnSharedCoreServices> {
  std::unique_ptr<const PgnValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PgnCoreServices& services);

}  // namespace pgn
