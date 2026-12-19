// The services of the rfc3080 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "rfc3080/validation/Rfc3080Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace rfc3080 {

struct Rfc3080SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Rfc3080CoreServices
    : cursiv::CoreServicesFor<Rfc3080SharedCoreServices> {
  std::unique_ptr<const Rfc3080Validator> validator;

  using CoreServicesFor::CoreServicesFor;

  // Lists the services after the default ones, so that a missing required
  // service is reported by name. Add a line for each service you add.
  void visitServices(cursiv::FunctionRef<void(const cursiv::ServiceSlot&)>
                         yield) const override {
    cursiv::CoreServices::visitServices(yield);
    yield({"validator", true, validator != nullptr});
  }
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Rfc3080CoreServices& services);

}  // namespace rfc3080
