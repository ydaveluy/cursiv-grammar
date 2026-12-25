// The services of the idl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "idl/validation/IdlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace idl {

struct IdlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct IdlCoreServices : cursiv::CoreServicesFor<IdlSharedCoreServices> {
  std::unique_ptr<const IdlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(IdlCoreServices& services);

}  // namespace idl
