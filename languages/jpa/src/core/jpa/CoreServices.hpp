// The services of the jpa language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "jpa/validation/JpaValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace jpa {

struct JpaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct JpaCoreServices : cursiv::CoreServicesFor<JpaSharedCoreServices> {
  std::unique_ptr<const JpaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(JpaCoreServices& services);

}  // namespace jpa
