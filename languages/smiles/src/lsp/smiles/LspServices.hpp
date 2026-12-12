// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "smiles/CoreServices.hpp"

namespace smiles {

struct SmilesSharedServices : SmilesSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SmilesServices final
    : cursiv::LspServicesFor<SmilesCoreServices, SmilesSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace smiles
