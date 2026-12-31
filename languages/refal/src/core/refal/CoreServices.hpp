// The services of the refal language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "refal/validation/RefalValidator.hpp"
#include "refal/workspace/RefalWorkspaceManager.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace refal {

struct RefalSharedCoreServices : virtual cursiv::SharedCoreServices {
  RefalSharedCoreServices() {
    workspaceManager = std::make_unique<RefalWorkspaceManager>(*this);
  }
};

struct RefalCoreServices : cursiv::CoreServicesFor<RefalSharedCoreServices> {
  std::unique_ptr<const RefalValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RefalCoreServices& services);

}  // namespace refal
