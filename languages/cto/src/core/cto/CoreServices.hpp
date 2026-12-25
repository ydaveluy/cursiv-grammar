// The services of the cto language.
#pragma once

#include <memory>

#include "cto/validation/CtoValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace cto {

struct CtoSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CtoCoreServices : cursiv::CoreServicesFor<CtoSharedCoreServices> {
  std::unique_ptr<const CtoValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CtoCoreServices& services);

}  // namespace cto
