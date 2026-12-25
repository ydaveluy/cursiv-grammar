// The services of the srt language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "srt/validation/SrtValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace srt {

struct SrtSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SrtCoreServices : cursiv::CoreServicesFor<SrtSharedCoreServices> {
  std::unique_ptr<const SrtValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SrtCoreServices& services);

}  // namespace srt
