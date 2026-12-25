// The services of the javacc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "javacc/validation/JavaccValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace javacc {

struct JavaccSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct JavaccCoreServices : cursiv::CoreServicesFor<JavaccSharedCoreServices> {
  std::unique_ptr<const JavaccValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(JavaccCoreServices& services);

}  // namespace javacc
