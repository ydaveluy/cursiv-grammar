// The services of the caql language.
#pragma once

#include <memory>

#include "caql/validation/CaqlValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace caql {

struct CaqlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CaqlCoreServices : cursiv::CoreServicesFor<CaqlSharedCoreServices> {
  std::unique_ptr<const CaqlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CaqlCoreServices& services);

}  // namespace caql
