// The services of the iri language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "iri/validation/IriValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace iri {

struct IriSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct IriCoreServices : cursiv::CoreServicesFor<IriSharedCoreServices> {
  std::unique_ptr<const IriValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(IriCoreServices& services);

}  // namespace iri
