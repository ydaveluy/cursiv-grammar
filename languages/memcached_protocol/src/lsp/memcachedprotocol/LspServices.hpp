// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "memcachedprotocol/CoreServices.hpp"

namespace memcachedprotocol {

struct MemcachedProtocolSharedServices : MemcachedProtocolSharedCoreServices,
                                         cursiv::SharedLspServices {};

struct MemcachedProtocolServices final
    : cursiv::LspServicesFor<MemcachedProtocolCoreServices,
                             MemcachedProtocolSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace memcachedprotocol
