// The services of the joss language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "joss/validation/JossValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace joss {

struct JossSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct JossCoreServices : cursiv::CoreServicesFor<JossSharedCoreServices> {
  std::unique_ptr<const JossValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(JossCoreServices& services);

}  // namespace joss
