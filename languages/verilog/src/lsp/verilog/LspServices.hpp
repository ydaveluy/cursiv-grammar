// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "verilog/CoreServices.hpp"

namespace verilog {

struct VerilogSharedServices : VerilogSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct VerilogServices final
    : cursiv::LspServicesFor<VerilogCoreServices, VerilogSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace verilog
