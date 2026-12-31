// The services of the bison language.
#pragma once

#include <memory>

#include "bison/validation/BisonValidator.hpp"
#include "bison/workspace/BisonWorkspaceManager.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace bison {

struct BisonSharedCoreServices : virtual cursiv::SharedCoreServices {
  BisonSharedCoreServices() {
    workspaceManager = std::make_unique<BisonWorkspaceManager>(*this);
  }
};

struct BisonCoreServices : cursiv::CoreServicesFor<BisonSharedCoreServices> {
  std::unique_ptr<const BisonValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(BisonCoreServices& services);

}  // namespace bison
