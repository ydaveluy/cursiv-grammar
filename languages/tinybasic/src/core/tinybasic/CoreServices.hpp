// The services of the tinybasic language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "tinybasic/validation/TinybasicValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace tinybasic {

struct TinybasicSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TinybasicCoreServices
    : cursiv::CoreServicesFor<TinybasicSharedCoreServices> {
  std::unique_ptr<const TinybasicValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TinybasicCoreServices& services);

}  // namespace tinybasic
