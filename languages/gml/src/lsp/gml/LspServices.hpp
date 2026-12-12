// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "gml/CoreServices.hpp"

namespace gml {

struct GmlSharedServices : GmlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GmlServices final
    : cursiv::LspServicesFor<GmlCoreServices, GmlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace gml
