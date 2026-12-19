// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "asn/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace asn {

struct AsnSharedServices : AsnSharedCoreServices, cursiv::SharedLspServices {};

struct AsnServices final
    : cursiv::LspServicesFor<AsnCoreServices, AsnSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace asn
