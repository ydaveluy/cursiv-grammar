// The services of the iso8601 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "iso8601/validation/Iso8601Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace iso8601 {

struct Iso8601SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Iso8601CoreServices
    : cursiv::CoreServicesFor<Iso8601SharedCoreServices> {
  std::unique_ptr<const Iso8601Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Iso8601CoreServices& services);

}  // namespace iso8601
