// The services of the action language.
#pragma once

#include <memory>

#include "action/validation/ActionValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace action {

struct ActionSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ActionCoreServices : cursiv::CoreServicesFor<ActionSharedCoreServices> {
  std::unique_ptr<const ActionValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ActionCoreServices& services);

}  // namespace action
