// The services of the arithmetic language.
#pragma once

#include <memory>

#include "arithmetic/validation/ArithmeticValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace arithmetic {

struct ArithmeticSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ArithmeticCoreServices
    : cursiv::CoreServicesFor<ArithmeticSharedCoreServices> {
  std::unique_ptr<const ArithmeticValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ArithmeticCoreServices& services);

}  // namespace arithmetic
