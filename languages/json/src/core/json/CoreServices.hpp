// The services of the json language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "json/validation/JsonValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace json {

struct JsonSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct JsonCoreServices : cursiv::CoreServicesFor<JsonSharedCoreServices> {
  std::unique_ptr<const JsonValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(JsonCoreServices& services);

}  // namespace json
