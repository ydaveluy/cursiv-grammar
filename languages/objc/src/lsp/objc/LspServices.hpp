// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "objc/CoreServices.hpp"

namespace objc {

struct ObjcSharedServices : ObjcSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ObjcServices final
    : cursiv::LspServicesFor<ObjcCoreServices, ObjcSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace objc
