// The services of the rfc1960 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "rfc1960/validation/Rfc1960Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace rfc1960 {

struct Rfc1960SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Rfc1960CoreServices
    : cursiv::CoreServicesFor<Rfc1960SharedCoreServices> {
  std::unique_ptr<const Rfc1960Validator> validator;

  explicit Rfc1960CoreServices(Rfc1960SharedCoreServices &sharedServices)
      : CoreServicesFor(sharedServices) {}

  // Lists the services after the default ones, so that a missing required
  // service is reported by name. Add a line for each service you add.
  void visitServices(cursiv::FunctionRef<void(const cursiv::ServiceSlot &)>
                         yield) const override {
    cursiv::CoreServices::visitServices(yield);
    yield({"validator", true, validator != nullptr});
  }
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Rfc1960CoreServices &services);

} // namespace rfc1960
