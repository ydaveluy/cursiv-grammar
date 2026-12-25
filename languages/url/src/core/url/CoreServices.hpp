// The services of the url language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "url/validation/UrlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace url {

struct UrlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct UrlCoreServices : cursiv::CoreServicesFor<UrlSharedCoreServices> {
  std::unique_ptr<const UrlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(UrlCoreServices& services);

}  // namespace url
