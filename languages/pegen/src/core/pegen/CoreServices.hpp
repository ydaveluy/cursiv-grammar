// The services of the pegen language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pegen/validation/PegenValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pegen {

struct PegenSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PegenCoreServices : cursiv::CoreServicesFor<PegenSharedCoreServices> {
  std::unique_ptr<const PegenValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PegenCoreServices& services);

}  // namespace pegen
