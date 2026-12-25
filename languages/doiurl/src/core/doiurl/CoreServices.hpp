// The services of the doiurl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "doiurl/validation/DoiurlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace doiurl {

struct DoiurlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct DoiurlCoreServices : cursiv::CoreServicesFor<DoiurlSharedCoreServices> {
  std::unique_ptr<const DoiurlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(DoiurlCoreServices& services);

}  // namespace doiurl
