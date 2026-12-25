// The services of the dice language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "dice/validation/DiceValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace dice {

struct DiceSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct DiceCoreServices : cursiv::CoreServicesFor<DiceSharedCoreServices> {
  std::unique_ptr<const DiceValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(DiceCoreServices& services);

}  // namespace dice
