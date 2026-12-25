// The services of the lpc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "lpc/validation/LpcValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace lpc {

struct LpcSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LpcCoreServices : cursiv::CoreServicesFor<LpcSharedCoreServices> {
  std::unique_ptr<const LpcValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LpcCoreServices& services);

}  // namespace lpc
