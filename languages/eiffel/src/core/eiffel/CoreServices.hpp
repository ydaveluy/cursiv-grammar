// The services of the eiffel language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "eiffel/validation/EiffelValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace eiffel {

struct EiffelSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct EiffelCoreServices : cursiv::CoreServicesFor<EiffelSharedCoreServices> {
  std::unique_ptr<const EiffelValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(EiffelCoreServices& services);

}  // namespace eiffel
