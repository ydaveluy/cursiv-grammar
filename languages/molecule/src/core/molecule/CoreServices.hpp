// The services of the molecule language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "molecule/validation/MoleculeValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace molecule {

struct MoleculeSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MoleculeCoreServices
    : cursiv::CoreServicesFor<MoleculeSharedCoreServices> {
  std::unique_ptr<const MoleculeValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MoleculeCoreServices& services);

}  // namespace molecule
