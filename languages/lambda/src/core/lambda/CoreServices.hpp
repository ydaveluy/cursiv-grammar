// The services of the lambda language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "lambda/validation/LambdaValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace lambda {

struct LambdaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LambdaCoreServices : cursiv::CoreServicesFor<LambdaSharedCoreServices> {
  std::unique_ptr<const LambdaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LambdaCoreServices& services);

}  // namespace lambda
