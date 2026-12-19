// The services of the racketbsl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "racketbsl/validation/RacketBslValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace racketbsl {

struct RacketBslSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RacketBslCoreServices
    : cursiv::CoreServicesFor<RacketBslSharedCoreServices> {
  std::unique_ptr<const RacketBslValidator> validator;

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
void install_core_module(RacketBslCoreServices& services);

}  // namespace racketbsl
