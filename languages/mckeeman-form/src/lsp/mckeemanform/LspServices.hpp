// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "mckeemanform/CoreServices.hpp"

namespace mckeemanform {

struct MckeemanFormSharedServices : MckeemanFormSharedCoreServices,
                                    cursiv::SharedLspServices {};

struct MckeemanFormServices final
    : cursiv::LspServicesFor<MckeemanFormCoreServices,
                             MckeemanFormSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace mckeemanform
