// The services of the java language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "java/validation/JavaValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace java {

struct JavaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct JavaCoreServices : cursiv::CoreServicesFor<JavaSharedCoreServices> {
  std::unique_ptr<const JavaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(JavaCoreServices& services);

}  // namespace java
