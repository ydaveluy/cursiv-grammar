// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "json/CoreServices.hpp"

namespace json {

struct JsonSharedServices : JsonSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct JsonServices final
    : cursiv::LspServicesFor<JsonCoreServices, JsonSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace json
