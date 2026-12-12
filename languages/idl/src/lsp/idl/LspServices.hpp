// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "idl/CoreServices.hpp"

namespace idl {

struct IdlSharedServices : IdlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct IdlServices final
    : cursiv::LspServicesFor<IdlCoreServices, IdlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace idl
