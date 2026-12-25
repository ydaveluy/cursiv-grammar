// The services of the gedcom language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "gedcom/validation/GedcomValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace gedcom {

struct GedcomSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct GedcomCoreServices : cursiv::CoreServicesFor<GedcomSharedCoreServices> {
  std::unique_ptr<const GedcomValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(GedcomCoreServices& services);

}  // namespace gedcom
