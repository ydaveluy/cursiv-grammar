// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "plucid/CoreServices.hpp"

namespace plucid {

struct PlucidSharedServices : PlucidSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PlucidServices final
    : cursiv::LspServicesFor<PlucidCoreServices, PlucidSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace plucid
