// The services of the useragent language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "useragent/validation/UseragentValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace useragent {

struct UseragentSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct UseragentCoreServices
    : cursiv::CoreServicesFor<UseragentSharedCoreServices> {
  std::unique_ptr<const UseragentValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(UseragentCoreServices& services);

}  // namespace useragent
