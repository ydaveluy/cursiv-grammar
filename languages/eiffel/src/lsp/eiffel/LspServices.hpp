// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "eiffel/CoreServices.hpp"

namespace eiffel {

struct EiffelSharedServices : EiffelSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct EiffelServices final
    : cursiv::LspServicesFor<EiffelCoreServices, EiffelSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace eiffel
