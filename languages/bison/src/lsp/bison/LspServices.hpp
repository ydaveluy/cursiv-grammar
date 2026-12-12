// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "bison/CoreServices.hpp"

namespace bison {

struct BisonSharedServices : BisonSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct BisonServices final
    : cursiv::LspServicesFor<BisonCoreServices, BisonSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bison
