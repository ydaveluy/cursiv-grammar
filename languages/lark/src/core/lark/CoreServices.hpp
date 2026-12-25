// The services of the lark language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "lark/validation/LarkValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace lark {

struct LarkSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LarkCoreServices : cursiv::CoreServicesFor<LarkSharedCoreServices> {
  std::unique_ptr<const LarkValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LarkCoreServices& services);

}  // namespace lark
