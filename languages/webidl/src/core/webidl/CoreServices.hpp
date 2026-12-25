// The services of the webidl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "webidl/validation/WebidlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace webidl {

struct WebidlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct WebidlCoreServices : cursiv::CoreServicesFor<WebidlSharedCoreServices> {
  std::unique_ptr<const WebidlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(WebidlCoreServices& services);

}  // namespace webidl
