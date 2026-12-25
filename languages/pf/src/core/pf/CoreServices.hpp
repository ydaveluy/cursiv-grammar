// The services of the pf language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pf/validation/PfValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pf {

struct PfSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PfCoreServices : cursiv::CoreServicesFor<PfSharedCoreServices> {
  std::unique_ptr<const PfValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PfCoreServices& services);

}  // namespace pf
