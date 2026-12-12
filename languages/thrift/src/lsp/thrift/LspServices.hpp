// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "thrift/CoreServices.hpp"

namespace thrift {

struct ThriftSharedServices : ThriftSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ThriftServices final
    : cursiv::LspServicesFor<ThriftCoreServices, ThriftSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace thrift
