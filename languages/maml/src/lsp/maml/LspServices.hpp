// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "maml/CoreServices.hpp"

namespace maml {

struct MamlSharedServices : MamlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MamlServices final
    : cursiv::LspServicesFor<MamlCoreServices, MamlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace maml
