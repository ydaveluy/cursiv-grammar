// The services of the angelscript language.
#pragma once

#include <memory>

#include "angelscript/validation/AngelscriptValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace angelscript {

struct AngelscriptSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AngelscriptCoreServices
    : cursiv::CoreServicesFor<AngelscriptSharedCoreServices> {
  std::unique_ptr<const AngelscriptValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AngelscriptCoreServices& services);

}  // namespace angelscript
