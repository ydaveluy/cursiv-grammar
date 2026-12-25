// The services of the pii language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pii/validation/PiiValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pii {

struct PiiSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PiiCoreServices : cursiv::CoreServicesFor<PiiSharedCoreServices> {
  std::unique_ptr<const PiiValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PiiCoreServices& services);

}  // namespace pii
