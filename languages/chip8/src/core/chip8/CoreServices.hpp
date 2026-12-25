// The services of the chip8 language.
#pragma once

#include <memory>

#include "chip8/validation/Chip8Validator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace chip8 {

struct Chip8SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Chip8CoreServices : cursiv::CoreServicesFor<Chip8SharedCoreServices> {
  std::unique_ptr<const Chip8Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Chip8CoreServices& services);

}  // namespace chip8
