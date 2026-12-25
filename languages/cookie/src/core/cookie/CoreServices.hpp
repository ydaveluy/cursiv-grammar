// The services of the cookie language.
#pragma once

#include <memory>

#include "cookie/validation/CookieValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace cookie {

struct CookieSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CookieCoreServices : cursiv::CoreServicesFor<CookieSharedCoreServices> {
  std::unique_ptr<const CookieValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CookieCoreServices& services);

}  // namespace cookie
