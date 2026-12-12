// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "recfile/CoreServices.hpp"

namespace recfile {

struct RecfileSharedServices : RecfileSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RecfileServices final
    : cursiv::LspServicesFor<RecfileCoreServices, RecfileSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace recfile
