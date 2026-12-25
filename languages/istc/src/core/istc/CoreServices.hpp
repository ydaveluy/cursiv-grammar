// The services of the istc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "istc/validation/IstcValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace istc {

struct IstcSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct IstcCoreServices : cursiv::CoreServicesFor<IstcSharedCoreServices> {
  std::unique_ptr<const IstcValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(IstcCoreServices& services);

}  // namespace istc
