// The services of the matlab language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "matlab/validation/MatlabValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace matlab {

struct MatlabSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MatlabCoreServices : cursiv::CoreServicesFor<MatlabSharedCoreServices> {
  std::unique_ptr<const MatlabValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MatlabCoreServices& services);

}  // namespace matlab
