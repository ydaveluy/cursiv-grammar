// The services of the fol language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "fol/validation/FolValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace fol {

struct FolSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct FolCoreServices : cursiv::CoreServicesFor<FolSharedCoreServices> {
  std::unique_ptr<const FolValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(FolCoreServices& services);

}  // namespace fol
