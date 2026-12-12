// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "gedcom/CoreServices.hpp"

namespace gedcom {

struct GedcomSharedServices : GedcomSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GedcomServices final
    : cursiv::LspServicesFor<GedcomCoreServices, GedcomSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace gedcom
