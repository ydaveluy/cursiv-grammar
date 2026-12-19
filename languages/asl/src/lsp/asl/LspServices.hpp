// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "asl/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace asl {

struct AslSharedServices : AslSharedCoreServices, cursiv::SharedLspServices {};

struct AslServices final
    : cursiv::LspServicesFor<AslCoreServices, AslSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace asl
