// The services of the antlr language.
#pragma once

#include <memory>

#include "antlr/validation/AntlrValidator.hpp"
#include "antlr/workspace/AntlrWorkspaceManager.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace antlr {

struct AntlrSharedCoreServices : virtual cursiv::SharedCoreServices {
  AntlrSharedCoreServices() {
    workspaceManager = std::make_unique<AntlrWorkspaceManager>(*this);
  }
};

struct AntlrCoreServices : cursiv::CoreServicesFor<AntlrSharedCoreServices> {
  std::unique_ptr<const AntlrValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AntlrCoreServices& services);

}  // namespace antlr
