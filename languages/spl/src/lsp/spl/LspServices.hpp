// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "spl/CoreServices.hpp"

namespace spl {

struct SplSharedServices : SplSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SplServices final
    : cursiv::LspServicesFor<SplCoreServices, SplSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace spl
