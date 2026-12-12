// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "newick/CoreServices.hpp"

namespace newick {

struct NewickSharedServices : NewickSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct NewickServices final
    : cursiv::LspServicesFor<NewickCoreServices, NewickSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace newick
