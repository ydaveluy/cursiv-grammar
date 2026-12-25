// The services of the romannumerals language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "romannumerals/validation/RomannumeralsValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace romannumerals {

struct RomannumeralsSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RomannumeralsCoreServices
    : cursiv::CoreServicesFor<RomannumeralsSharedCoreServices> {
  std::unique_ptr<const RomannumeralsValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RomannumeralsCoreServices& services);

}  // namespace romannumerals
