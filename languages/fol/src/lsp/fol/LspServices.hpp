// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "fol/CoreServices.hpp"

namespace fol {

struct FolSharedServices : FolSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct FolServices final
    : cursiv::LspServicesFor<FolCoreServices, FolSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace fol
