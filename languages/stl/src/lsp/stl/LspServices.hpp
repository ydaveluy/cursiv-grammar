// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "stl/CoreServices.hpp"

namespace stl {

struct StlSharedServices : StlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct StlServices final
    : cursiv::LspServicesFor<StlCoreServices, StlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace stl
