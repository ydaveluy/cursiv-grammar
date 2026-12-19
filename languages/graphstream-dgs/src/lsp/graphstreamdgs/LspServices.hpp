// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "graphstreamdgs/CoreServices.hpp"

namespace graphstreamdgs {

struct GraphstreamDgsSharedServices : GraphstreamDgsSharedCoreServices,
                                      cursiv::SharedLspServices {};

struct GraphstreamDgsServices final
    : cursiv::LspServicesFor<GraphstreamDgsCoreServices,
                             GraphstreamDgsSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace graphstreamdgs
