// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "metric/CoreServices.hpp"

namespace metric {

struct MetricSharedServices : MetricSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MetricServices final
    : cursiv::LspServicesFor<MetricCoreServices, MetricSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace metric
