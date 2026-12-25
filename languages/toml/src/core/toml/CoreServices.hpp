// The services of the toml language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "toml/validation/TomlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace toml {

struct TomlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TomlCoreServices : cursiv::CoreServicesFor<TomlSharedCoreServices> {
  std::unique_ptr<const TomlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TomlCoreServices& services);

}  // namespace toml
