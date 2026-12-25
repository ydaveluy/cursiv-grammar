// The services of the scala language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "scala/validation/ScalaValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace scala {

struct ScalaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ScalaCoreServices : cursiv::CoreServicesFor<ScalaSharedCoreServices> {
  std::unique_ptr<const ScalaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ScalaCoreServices& services);

}  // namespace scala
