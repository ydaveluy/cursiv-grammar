// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "tinyosnesc/CoreServices.hpp"

namespace tinyosnesc {

struct TinyosNescSharedServices : TinyosNescSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TinyosNescServices final
    : cursiv::LspServicesFor<TinyosNescCoreServices, TinyosNescSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace tinyosnesc
