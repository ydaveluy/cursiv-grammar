// The services of the aql language.
#pragma once

#include <memory>

#include "aql/validation/AqlValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace aql {

struct AqlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AqlCoreServices : cursiv::CoreServicesFor<AqlSharedCoreServices> {
  std::unique_ptr<const AqlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AqlCoreServices& services);

}  // namespace aql
