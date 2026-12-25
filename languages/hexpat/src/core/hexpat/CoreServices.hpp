// The services of the hexpat language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "hexpat/validation/HexpatValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace hexpat {

struct HexpatSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct HexpatCoreServices : cursiv::CoreServicesFor<HexpatSharedCoreServices> {
  std::unique_ptr<const HexpatValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(HexpatCoreServices& services);

}  // namespace hexpat
