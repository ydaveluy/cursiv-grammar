// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "less/CoreServices.hpp"

namespace less {

struct LessSharedServices : LessSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LessServices final
    : cursiv::LspServicesFor<LessCoreServices, LessSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace less
