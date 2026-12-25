// The services of the rego language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "rego/validation/RegoValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace rego {

struct RegoSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RegoCoreServices : cursiv::CoreServicesFor<RegoSharedCoreServices> {
  std::unique_ptr<const RegoValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RegoCoreServices& services);

}  // namespace rego
