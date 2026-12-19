// The services of the bicep language.
#pragma once

#include <memory>

#include "bicep/validation/BicepValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace bicep {

struct BicepSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct BicepCoreServices : cursiv::CoreServicesFor<BicepSharedCoreServices> {
  std::unique_ptr<const BicepValidator> validator;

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
void install_core_module(BicepCoreServices& services);

}  // namespace bicep
