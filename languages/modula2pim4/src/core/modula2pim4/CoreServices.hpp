// The services of the modula2pim4 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "modula2pim4/validation/Modula2pim4Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace modula2pim4 {

struct Modula2pim4SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Modula2pim4CoreServices
    : cursiv::CoreServicesFor<Modula2pim4SharedCoreServices> {
  std::unique_ptr<const Modula2pim4Validator> validator;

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
void install_core_module(Modula2pim4CoreServices& services);

}  // namespace modula2pim4
