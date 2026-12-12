// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "fortran/CoreServices.hpp"

namespace fortran {

struct FortranSharedServices : FortranSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct FortranServices final
    : cursiv::LspServicesFor<FortranCoreServices, FortranSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace fortran
