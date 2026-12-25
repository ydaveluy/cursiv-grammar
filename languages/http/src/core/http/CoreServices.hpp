// The services of the http language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "http/validation/HttpValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace http {

struct HttpSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct HttpCoreServices : cursiv::CoreServicesFor<HttpSharedCoreServices> {
  std::unique_ptr<const HttpValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(HttpCoreServices& services);

}  // namespace http
