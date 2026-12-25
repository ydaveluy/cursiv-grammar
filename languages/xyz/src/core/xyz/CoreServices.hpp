// The services of the xyz language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "xyz/validation/XyzValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace xyz {

struct XyzSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct XyzCoreServices : cursiv::CoreServicesFor<XyzSharedCoreServices> {
  std::unique_ptr<const XyzValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(XyzCoreServices& services);

}  // namespace xyz
