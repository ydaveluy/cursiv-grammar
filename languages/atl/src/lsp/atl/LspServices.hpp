// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "atl/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace atl {

struct AtlSharedServices : AtlSharedCoreServices, cursiv::SharedLspServices {};

struct AtlServices final
    : cursiv::LspServicesFor<AtlCoreServices, AtlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace atl
