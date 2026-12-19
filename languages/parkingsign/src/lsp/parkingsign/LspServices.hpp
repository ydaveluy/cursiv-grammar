// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "parkingsign/CoreServices.hpp"

namespace parkingsign {

struct ParkingsignSharedServices : ParkingsignSharedCoreServices,
                                   cursiv::SharedLspServices {};

struct ParkingsignServices final
    : cursiv::LspServicesFor<ParkingsignCoreServices,
                             ParkingsignSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace parkingsign
