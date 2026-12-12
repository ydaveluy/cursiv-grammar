// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "erlang/CoreServices.hpp"

namespace erlang {

struct ErlangSharedServices : ErlangSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ErlangServices final
    : cursiv::LspServicesFor<ErlangCoreServices, ErlangSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace erlang
