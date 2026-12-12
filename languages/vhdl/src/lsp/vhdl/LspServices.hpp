// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "vhdl/CoreServices.hpp"

namespace vhdl {

struct VhdlSharedServices : VhdlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct VhdlServices final
    : cursiv::LspServicesFor<VhdlCoreServices, VhdlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace vhdl
