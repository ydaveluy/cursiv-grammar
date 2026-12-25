// The services of the ruleworks language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "ruleworks/validation/RuleworksValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace ruleworks {

struct RuleworksSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RuleworksCoreServices
    : cursiv::CoreServicesFor<RuleworksSharedCoreServices> {
  std::unique_ptr<const RuleworksValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RuleworksCoreServices& services);

}  // namespace ruleworks
