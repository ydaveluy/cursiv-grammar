// The services of the php language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "php/validation/PhpValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace php {

struct PhpSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PhpCoreServices : cursiv::CoreServicesFor<PhpSharedCoreServices> {
  std::unique_ptr<const PhpValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PhpCoreServices& services);

}  // namespace php
