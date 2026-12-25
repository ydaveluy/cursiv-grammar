// The services of the verilog language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "verilog/validation/VerilogValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace verilog {

struct VerilogSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct VerilogCoreServices
    : cursiv::CoreServicesFor<VerilogSharedCoreServices> {
  std::unique_ptr<const VerilogValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(VerilogCoreServices& services);

}  // namespace verilog
