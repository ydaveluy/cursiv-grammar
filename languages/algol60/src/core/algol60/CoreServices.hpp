// The services of the algol60 language.
#pragma once

#include <memory>

#include "algol60/validation/Algol60Validator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace algol60 {

struct Algol60SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Algol60CoreServices
    : cursiv::CoreServicesFor<Algol60SharedCoreServices> {
  std::unique_ptr<const Algol60Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Algol60CoreServices& services);

}  // namespace algol60
