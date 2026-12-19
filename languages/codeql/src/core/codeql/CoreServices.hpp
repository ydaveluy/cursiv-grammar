// The services of the codeql language.
#pragma once

#include <memory>

#include "codeql/validation/CodeqlValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace codeql {

struct CodeqlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CodeqlCoreServices : cursiv::CoreServicesFor<CodeqlSharedCoreServices> {
  std::unique_ptr<const CodeqlValidator> validator;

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
void install_core_module(CodeqlCoreServices& services);

}  // namespace codeql
