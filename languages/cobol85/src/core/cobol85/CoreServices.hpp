// The services of the cobol85 language.
#pragma once

#include <memory>

#include "cobol85/validation/Cobol85Validator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace cobol85 {

struct Cobol85SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Cobol85CoreServices
    : cursiv::CoreServicesFor<Cobol85SharedCoreServices> {
  std::unique_ptr<const Cobol85Validator> validator;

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
void install_core_module(Cobol85CoreServices& services);

}  // namespace cobol85
