// The services of the logo language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "logo/validation/LogoValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace logo {

struct LogoSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LogoCoreServices : cursiv::CoreServicesFor<LogoSharedCoreServices> {
  std::unique_ptr<const LogoValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LogoCoreServices& services);

}  // namespace logo
