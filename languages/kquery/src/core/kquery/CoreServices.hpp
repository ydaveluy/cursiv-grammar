// The services of the kquery language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "kquery/validation/KqueryValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace kquery {

struct KquerySharedCoreServices : virtual cursiv::SharedCoreServices {};

struct KqueryCoreServices : cursiv::CoreServicesFor<KquerySharedCoreServices> {
  std::unique_ptr<const KqueryValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(KqueryCoreServices& services);

}  // namespace kquery
