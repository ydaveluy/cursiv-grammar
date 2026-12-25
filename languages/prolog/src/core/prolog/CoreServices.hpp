// The services of the prolog language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "prolog/validation/PrologValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace prolog {

struct PrologSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PrologCoreServices : cursiv::CoreServicesFor<PrologSharedCoreServices> {
  std::unique_ptr<const PrologValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PrologCoreServices& services);

}  // namespace prolog
