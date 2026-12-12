// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "bencoding/CoreServices.hpp"

namespace bencoding {

struct BencodingSharedServices : BencodingSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct BencodingServices final
    : cursiv::LspServicesFor<BencodingCoreServices, BencodingSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bencoding
