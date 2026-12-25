// The services of the vhdl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "vhdl/validation/VhdlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace vhdl {

struct VhdlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct VhdlCoreServices : cursiv::CoreServicesFor<VhdlSharedCoreServices> {
  std::unique_ptr<const VhdlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(VhdlCoreServices& services);

}  // namespace vhdl
