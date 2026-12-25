// The services of the rfc1035 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "rfc1035/validation/Rfc1035Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace rfc1035 {

struct Rfc1035SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Rfc1035CoreServices
    : cursiv::CoreServicesFor<Rfc1035SharedCoreServices> {
  std::unique_ptr<const Rfc1035Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Rfc1035CoreServices& services);

}  // namespace rfc1035
