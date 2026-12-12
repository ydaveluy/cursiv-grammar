// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "lisp/CoreServices.hpp"

namespace lisp {

struct LispSharedServices : LispSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LispServices final
    : cursiv::LspServicesFor<LispCoreServices, LispSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace lisp
