// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pddl/CoreServices.hpp"

namespace pddl {

struct PddlSharedServices : PddlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PddlServices final
    : cursiv::LspServicesFor<PddlCoreServices, PddlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pddl
