// The services of the typescript language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "typescript/validation/TypeScriptValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace typescript {

struct TypeScriptSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TypeScriptCoreServices
    : cursiv::CoreServicesFor<TypeScriptSharedCoreServices> {
  std::unique_ptr<const TypeScriptValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TypeScriptCoreServices& services);

}  // namespace typescript
