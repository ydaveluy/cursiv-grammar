// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "antlr/CoreServices.hpp"

namespace antlr {

struct AntlrSharedServices : AntlrSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AntlrServices final
    : cursiv::LspServicesFor<AntlrCoreServices, AntlrSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace antlr
