// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "hypertalk/CoreServices.hpp"

namespace hypertalk {

struct HypertalkSharedServices : HypertalkSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct HypertalkServices final
    : cursiv::LspServicesFor<HypertalkCoreServices, HypertalkSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace hypertalk
