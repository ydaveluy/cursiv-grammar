// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "janus/CoreServices.hpp"

namespace janus {

struct JanusSharedServices : JanusSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct JanusServices final
    : cursiv::LspServicesFor<JanusCoreServices, JanusSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace janus
