// The services of the smalltalk language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "smalltalk/validation/SmalltalkValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace smalltalk {

struct SmalltalkSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SmalltalkCoreServices
    : cursiv::CoreServicesFor<SmalltalkSharedCoreServices> {
  std::unique_ptr<const SmalltalkValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SmalltalkCoreServices& services);

}  // namespace smalltalk
