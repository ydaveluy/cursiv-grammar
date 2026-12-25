// The services of the telephone language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "telephone/validation/TelephoneValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace telephone {

struct TelephoneSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TelephoneCoreServices
    : cursiv::CoreServicesFor<TelephoneSharedCoreServices> {
  std::unique_ptr<const TelephoneValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TelephoneCoreServices& services);

}  // namespace telephone
