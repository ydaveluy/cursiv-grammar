// The services of the gql language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "gql/validation/GqlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace gql {

struct GqlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct GqlCoreServices : cursiv::CoreServicesFor<GqlSharedCoreServices> {
  std::unique_ptr<const GqlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(GqlCoreServices& services);

}  // namespace gql
