// The services of the smiles language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "smiles/validation/SmilesValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace smiles {

struct SmilesSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SmilesCoreServices : cursiv::CoreServicesFor<SmilesSharedCoreServices> {
  std::unique_ptr<const SmilesValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SmilesCoreServices& services);

}  // namespace smiles
