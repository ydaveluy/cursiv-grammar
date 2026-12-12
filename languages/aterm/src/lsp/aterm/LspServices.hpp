// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "aterm/CoreServices.hpp"

namespace aterm {

struct AtermSharedServices : AtermSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AtermServices final
    : cursiv::LspServicesFor<AtermCoreServices, AtermSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace aterm
