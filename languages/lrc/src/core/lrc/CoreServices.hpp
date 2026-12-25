// The services of the lrc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "lrc/validation/LrcValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace lrc {

struct LrcSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LrcCoreServices : cursiv::CoreServicesFor<LrcSharedCoreServices> {
  std::unique_ptr<const LrcValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LrcCoreServices& services);

}  // namespace lrc
