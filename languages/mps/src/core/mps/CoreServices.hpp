// The services of the mps language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "mps/validation/MpsValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace mps {

struct MpsSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MpsCoreServices : cursiv::CoreServicesFor<MpsSharedCoreServices> {
  std::unique_ptr<const MpsValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MpsCoreServices& services);

}  // namespace mps
