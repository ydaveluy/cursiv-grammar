// The services of the sapf language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "sapf/validation/SapfValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace sapf {

struct SapfSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SapfCoreServices : cursiv::CoreServicesFor<SapfSharedCoreServices> {
  std::unique_ptr<const SapfValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SapfCoreServices& services);

}  // namespace sapf
