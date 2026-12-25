// The services of the bcpl language.
#pragma once

#include <memory>

#include "bcpl/validation/BcplValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace bcpl {

struct BcplSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct BcplCoreServices : cursiv::CoreServicesFor<BcplSharedCoreServices> {
  std::unique_ptr<const BcplValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(BcplCoreServices& services);

}  // namespace bcpl
