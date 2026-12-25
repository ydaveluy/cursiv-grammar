// The services of the dcm language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "dcm/validation/DcmValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace dcm {

struct DcmSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct DcmCoreServices : cursiv::CoreServicesFor<DcmSharedCoreServices> {
  std::unique_ptr<const DcmValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(DcmCoreServices& services);

}  // namespace dcm
