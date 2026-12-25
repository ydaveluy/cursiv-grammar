// The services of the ltl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "ltl/validation/LtlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace ltl {

struct LtlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LtlCoreServices : cursiv::CoreServicesFor<LtlSharedCoreServices> {
  std::unique_ptr<const LtlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LtlCoreServices& services);

}  // namespace ltl
