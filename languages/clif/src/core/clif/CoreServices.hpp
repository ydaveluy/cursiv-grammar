// The services of the clif language.
#pragma once

#include <memory>

#include "clif/validation/ClifValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace clif {

struct ClifSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ClifCoreServices : cursiv::CoreServicesFor<ClifSharedCoreServices> {
  std::unique_ptr<const ClifValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ClifCoreServices& services);

}  // namespace clif
