// The services of the vb6 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "vb6/validation/Vb6Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace vb6 {

struct Vb6SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Vb6CoreServices : cursiv::CoreServicesFor<Vb6SharedCoreServices> {
  std::unique_ptr<const Vb6Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Vb6CoreServices& services);

}  // namespace vb6
