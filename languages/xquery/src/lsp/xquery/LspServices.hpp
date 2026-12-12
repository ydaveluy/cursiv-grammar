// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "xquery/CoreServices.hpp"

namespace xquery {

struct XQuerySharedServices : XQuerySharedCoreServices,
                                           cursiv::SharedLspServices {};

struct XQueryServices final
    : cursiv::LspServicesFor<XQueryCoreServices, XQuerySharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace xquery
