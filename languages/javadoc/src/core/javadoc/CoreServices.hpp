// The services of the javadoc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "javadoc/validation/JavadocValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace javadoc {

struct JavadocSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct JavadocCoreServices
    : cursiv::CoreServicesFor<JavadocSharedCoreServices> {
  std::unique_ptr<const JavadocValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(JavadocCoreServices& services);

}  // namespace javadoc
