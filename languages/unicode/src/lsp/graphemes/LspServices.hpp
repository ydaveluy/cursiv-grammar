// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "graphemes/CoreServices.hpp"

namespace graphemes {

struct GraphemesSharedServices : GraphemesSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GraphemesServices final
    : cursiv::LspServicesFor<GraphemesCoreServices, GraphemesSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace graphemes
