// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "telephone/CoreServices.hpp"

namespace telephone {

struct TelephoneSharedServices : TelephoneSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TelephoneServices final
    : cursiv::LspServicesFor<TelephoneCoreServices, TelephoneSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace telephone
