// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "json5/CoreServices.hpp"

namespace json5 {

struct Json5SharedServices : Json5SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Json5Services final
    : cursiv::LspServicesFor<Json5CoreServices, Json5SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace json5
