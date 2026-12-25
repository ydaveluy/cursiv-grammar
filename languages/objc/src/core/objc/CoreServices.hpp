// The services of the objc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "objc/validation/ObjcValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace objc {

struct ObjcSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ObjcCoreServices : cursiv::CoreServicesFor<ObjcSharedCoreServices> {
  std::unique_ptr<const ObjcValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ObjcCoreServices& services);

}  // namespace objc
