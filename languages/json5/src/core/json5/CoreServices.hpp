// The services of the json5 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "json5/validation/Json5Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace json5 {

struct Json5SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Json5CoreServices : cursiv::CoreServicesFor<Json5SharedCoreServices> {
  std::unique_ptr<const Json5Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Json5CoreServices& services);

}  // namespace json5
