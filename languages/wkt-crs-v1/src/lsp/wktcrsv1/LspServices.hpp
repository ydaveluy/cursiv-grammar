// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "wktcrsv1/CoreServices.hpp"

namespace wktcrsv1 {

struct WktCrsV1SharedServices : WktCrsV1SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct WktCrsV1Services final
    : cursiv::LspServicesFor<WktCrsV1CoreServices, WktCrsV1SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace wktcrsv1
