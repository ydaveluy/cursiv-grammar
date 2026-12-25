// The services of the pbm language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pbm/validation/PbmValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pbm {

struct PbmSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PbmCoreServices : cursiv::CoreServicesFor<PbmSharedCoreServices> {
  std::unique_ptr<const PbmValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PbmCoreServices& services);

}  // namespace pbm
