// The services of the morsecode language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "morsecode/validation/MorsecodeValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace morsecode {

struct MorsecodeSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MorsecodeCoreServices
    : cursiv::CoreServicesFor<MorsecodeSharedCoreServices> {
  std::unique_ptr<const MorsecodeValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MorsecodeCoreServices& services);

}  // namespace morsecode
