// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "capnproto/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace capnproto {

struct CapnprotoSharedServices : CapnprotoSharedCoreServices,
                                 cursiv::SharedLspServices {};

struct CapnprotoServices final
    : cursiv::LspServicesFor<CapnprotoCoreServices, CapnprotoSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace capnproto
