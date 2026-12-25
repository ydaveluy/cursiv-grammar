// The services of the cql language.
#pragma once

#include <memory>

#include "cql/validation/CqlValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace cql {

struct CqlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CqlCoreServices : cursiv::CoreServicesFor<CqlSharedCoreServices> {
  std::unique_ptr<const CqlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CqlCoreServices& services);

}  // namespace cql
