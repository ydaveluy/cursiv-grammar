// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "powerbuilderdw/CoreServices.hpp"

namespace powerbuilderdw {

struct PowerbuilderdwSharedServices : PowerbuilderdwSharedCoreServices,
                                      cursiv::SharedLspServices {};

struct PowerbuilderdwServices final
    : cursiv::LspServicesFor<PowerbuilderdwCoreServices,
                             PowerbuilderdwSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace powerbuilderdw
