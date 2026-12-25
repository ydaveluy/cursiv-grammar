// The services of the vmf language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "vmf/validation/VmfValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace vmf {

struct VmfSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct VmfCoreServices : cursiv::CoreServicesFor<VmfSharedCoreServices> {
  std::unique_ptr<const VmfValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(VmfCoreServices& services);

}  // namespace vmf
