// The services of the cql3 language.
#pragma once

#include <memory>

#include "cql3/validation/Cql3Validator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace cql3 {

struct Cql3SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Cql3CoreServices : cursiv::CoreServicesFor<Cql3SharedCoreServices> {
  std::unique_ptr<const Cql3Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Cql3CoreServices& services);

}  // namespace cql3
