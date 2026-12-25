// The services of the itn language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "itn/validation/ItnValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace itn {

struct ItnSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ItnCoreServices : cursiv::CoreServicesFor<ItnSharedCoreServices> {
  std::unique_ptr<const ItnValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ItnCoreServices& services);

}  // namespace itn
