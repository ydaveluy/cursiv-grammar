// The services of the miniscript language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "miniscript/validation/MiniscriptValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace miniscript {

struct MiniscriptSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MiniscriptCoreServices
    : cursiv::CoreServicesFor<MiniscriptSharedCoreServices> {
  std::unique_ptr<const MiniscriptValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MiniscriptCoreServices& services);

}  // namespace miniscript
