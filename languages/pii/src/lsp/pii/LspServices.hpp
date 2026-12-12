// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pii/CoreServices.hpp"

namespace pii {

struct PiiSharedServices : PiiSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PiiServices final
    : cursiv::LspServicesFor<PiiCoreServices, PiiSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pii
