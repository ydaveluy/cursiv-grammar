// The services of the geekcode language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "geekcode/validation/GeekcodeValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace geekcode {

struct GeekcodeSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct GeekcodeCoreServices
    : cursiv::CoreServicesFor<GeekcodeSharedCoreServices> {
  std::unique_ptr<const GeekcodeValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(GeekcodeCoreServices& services);

}  // namespace geekcode
