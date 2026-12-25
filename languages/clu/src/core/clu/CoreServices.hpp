// The services of the clu language.
#pragma once

#include <memory>

#include "clu/validation/CluValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace clu {

struct CluSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CluCoreServices : cursiv::CoreServicesFor<CluSharedCoreServices> {
  std::unique_ptr<const CluValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CluCoreServices& services);

}  // namespace clu
