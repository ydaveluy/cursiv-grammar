// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "golang/CoreServices.hpp"

namespace golang {

struct GolangSharedServices : GolangSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GolangServices final
    : cursiv::LspServicesFor<GolangCoreServices, GolangSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace golang
