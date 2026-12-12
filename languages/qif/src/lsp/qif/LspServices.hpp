// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "qif/CoreServices.hpp"

namespace qif {

struct QifSharedServices : QifSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct QifServices final
    : cursiv::LspServicesFor<QifCoreServices, QifSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace qif
