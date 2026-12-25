// The services of the solidity language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "solidity/validation/SolidityValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace solidity {

struct SoliditySharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SolidityCoreServices
    : cursiv::CoreServicesFor<SoliditySharedCoreServices> {
  std::unique_ptr<const SolidityValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SolidityCoreServices& services);

}  // namespace solidity
