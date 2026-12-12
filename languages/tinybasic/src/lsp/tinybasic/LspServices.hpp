// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "tinybasic/CoreServices.hpp"

namespace tinybasic {

struct TinybasicSharedServices : TinybasicSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TinybasicServices final
    : cursiv::LspServicesFor<TinybasicCoreServices, TinybasicSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace tinybasic
