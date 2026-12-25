// The services of the sysmlv2 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "sysmlv2/validation/SysmlV2Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace sysmlv2 {

struct SysmlV2SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SysmlV2CoreServices
    : cursiv::CoreServicesFor<SysmlV2SharedCoreServices> {
  std::unique_ptr<const SysmlV2Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SysmlV2CoreServices& services);

}  // namespace sysmlv2
