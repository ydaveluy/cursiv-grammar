// The services of the calculator language.
#pragma once

#include <memory>

#include "calculator/validation/CalculatorValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace calculator {

struct CalculatorSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CalculatorCoreServices
    : cursiv::CoreServicesFor<CalculatorSharedCoreServices> {
  std::unique_ptr<const CalculatorValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CalculatorCoreServices& services);

}  // namespace calculator
