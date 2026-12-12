// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "peoplecode/CoreServices.hpp"

namespace peoplecode {

struct PeoplecodeSharedServices : PeoplecodeSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PeoplecodeServices final
    : cursiv::LspServicesFor<PeoplecodeCoreServices, PeoplecodeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace peoplecode
