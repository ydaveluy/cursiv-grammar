// The services of the asl language.
#pragma once

#include <memory>

#include "asl/validation/AslValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace asl {

struct AslSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AslCoreServices : cursiv::CoreServicesFor<AslSharedCoreServices> {
  std::unique_ptr<const AslValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AslCoreServices& services);

}  // namespace asl
