// The services of the spl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "spl/validation/SplValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace spl {

struct SplSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SplCoreServices : cursiv::CoreServicesFor<SplSharedCoreServices> {
  std::unique_ptr<const SplValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SplCoreServices& services);

}  // namespace spl
