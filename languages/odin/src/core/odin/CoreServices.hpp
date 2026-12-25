// The services of the odin language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "odin/validation/OdinValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace odin {

struct OdinSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct OdinCoreServices : cursiv::CoreServicesFor<OdinSharedCoreServices> {
  std::unique_ptr<const OdinValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(OdinCoreServices& services);

}  // namespace odin
