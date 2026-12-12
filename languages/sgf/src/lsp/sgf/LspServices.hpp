// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "sgf/CoreServices.hpp"

namespace sgf {

struct SgfSharedServices : SgfSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SgfServices final
    : cursiv::LspServicesFor<SgfCoreServices, SgfSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace sgf
