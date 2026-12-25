// The services of the edif300 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "edif300/validation/Edif300Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace edif300 {

struct Edif300SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Edif300CoreServices
    : cursiv::CoreServicesFor<Edif300SharedCoreServices> {
  std::unique_ptr<const Edif300Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Edif300CoreServices& services);

}  // namespace edif300
