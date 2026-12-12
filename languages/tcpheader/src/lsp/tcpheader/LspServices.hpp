// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "tcpheader/CoreServices.hpp"

namespace tcpheader {

struct TcpheaderSharedServices : TcpheaderSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TcpheaderServices final
    : cursiv::LspServicesFor<TcpheaderCoreServices, TcpheaderSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace tcpheader
