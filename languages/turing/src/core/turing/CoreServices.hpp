// The services of the turing language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "turing/validation/TuringValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace turing {

struct TuringSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TuringCoreServices : cursiv::CoreServicesFor<TuringSharedCoreServices> {
  std::unique_ptr<const TuringValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TuringCoreServices& services);

}  // namespace turing
