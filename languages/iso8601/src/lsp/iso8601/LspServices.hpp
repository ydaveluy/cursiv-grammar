// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "iso8601/CoreServices.hpp"

namespace iso8601 {

struct Iso8601SharedServices : Iso8601SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Iso8601Services final
    : cursiv::LspServicesFor<Iso8601CoreServices, Iso8601SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace iso8601
