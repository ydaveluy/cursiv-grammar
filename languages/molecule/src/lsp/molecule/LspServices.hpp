// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "molecule/CoreServices.hpp"

namespace molecule {

struct MoleculeSharedServices : MoleculeSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MoleculeServices final
    : cursiv::LspServicesFor<MoleculeCoreServices, MoleculeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace molecule
