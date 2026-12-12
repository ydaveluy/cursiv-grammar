// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "php/CoreServices.hpp"

namespace php {

struct PhpSharedServices : PhpSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PhpServices final
    : cursiv::LspServicesFor<PhpCoreServices, PhpSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace php
