// The services of the promql language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "promql/validation/PromqlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace promql {

struct PromqlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PromqlCoreServices : cursiv::CoreServicesFor<PromqlSharedCoreServices> {
  std::unique_ptr<const PromqlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PromqlCoreServices& services);

}  // namespace promql
