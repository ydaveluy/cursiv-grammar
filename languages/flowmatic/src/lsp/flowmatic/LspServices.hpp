// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "flowmatic/CoreServices.hpp"

namespace flowmatic {

struct FlowmaticSharedServices : FlowmaticSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct FlowmaticServices final
    : cursiv::LspServicesFor<FlowmaticCoreServices, FlowmaticSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace flowmatic
