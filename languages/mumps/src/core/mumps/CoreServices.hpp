// The services of the mumps language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "mumps/validation/MumpsValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace mumps {

struct MumpsSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MumpsCoreServices : cursiv::CoreServicesFor<MumpsSharedCoreServices> {
  std::unique_ptr<const MumpsValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MumpsCoreServices& services);

}  // namespace mumps
