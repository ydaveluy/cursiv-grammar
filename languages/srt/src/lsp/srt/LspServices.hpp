// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "srt/CoreServices.hpp"

namespace srt {

struct SrtSharedServices : SrtSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SrtServices final
    : cursiv::LspServicesFor<SrtCoreServices, SrtSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace srt
