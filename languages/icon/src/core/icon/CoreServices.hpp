// The services of the icon language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "icon/validation/IconValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace icon {

struct IconSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct IconCoreServices : cursiv::CoreServicesFor<IconSharedCoreServices> {
  std::unique_ptr<const IconValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(IconCoreServices& services);

}  // namespace icon
