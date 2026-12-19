// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "bison/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace bison {

struct BisonSharedServices : BisonSharedCoreServices,
                             cursiv::SharedLspServices {};

struct BisonServices final
    : cursiv::LspServicesFor<BisonCoreServices, BisonSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bison
