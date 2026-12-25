// The services of the pl0 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pl0/validation/Pl0Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pl0 {

struct Pl0SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Pl0CoreServices : cursiv::CoreServicesFor<Pl0SharedCoreServices> {
  std::unique_ptr<const Pl0Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Pl0CoreServices& services);

}  // namespace pl0
