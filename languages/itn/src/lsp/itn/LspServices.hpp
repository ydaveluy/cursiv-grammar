// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "itn/CoreServices.hpp"

namespace itn {

struct ItnSharedServices : ItnSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ItnServices final
    : cursiv::LspServicesFor<ItnCoreServices, ItnSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace itn
