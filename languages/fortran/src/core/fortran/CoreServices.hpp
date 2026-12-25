// The services of the fortran language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "fortran/validation/FortranValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace fortran {

struct FortranSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct FortranCoreServices
    : cursiv::CoreServicesFor<FortranSharedCoreServices> {
  std::unique_ptr<const FortranValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(FortranCoreServices& services);

}  // namespace fortran
