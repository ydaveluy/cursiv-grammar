// The services of the unrealangelscript language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "unrealangelscript/validation/UnrealAngelscriptValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace unrealangelscript {

struct UnrealAngelscriptSharedCoreServices
    : virtual cursiv::SharedCoreServices {};

struct UnrealAngelscriptCoreServices
    : cursiv::CoreServicesFor<UnrealAngelscriptSharedCoreServices> {
  std::unique_ptr<const UnrealAngelscriptValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(UnrealAngelscriptCoreServices& services);

}  // namespace unrealangelscript
