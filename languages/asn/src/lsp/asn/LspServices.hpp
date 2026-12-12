// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "asn/CoreServices.hpp"

namespace asn {

struct AsnSharedServices : AsnSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AsnServices final
    : cursiv::LspServicesFor<AsnCoreServices, AsnSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace asn
