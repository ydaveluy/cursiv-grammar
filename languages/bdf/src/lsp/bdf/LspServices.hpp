// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "bdf/CoreServices.hpp"

namespace bdf {

struct BdfSharedServices : BdfSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct BdfServices final
    : cursiv::LspServicesFor<BdfCoreServices, BdfSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bdf
