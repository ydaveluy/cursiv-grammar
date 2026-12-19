// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "romannumerals/CoreServices.hpp"

namespace romannumerals {

struct RomannumeralsSharedServices : RomannumeralsSharedCoreServices,
                                     cursiv::SharedLspServices {};

struct RomannumeralsServices final
    : cursiv::LspServicesFor<RomannumeralsCoreServices,
                             RomannumeralsSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace romannumerals
