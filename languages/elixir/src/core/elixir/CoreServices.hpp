// The services of the elixir language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "elixir/validation/ElixirValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace elixir {

struct ElixirSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ElixirCoreServices : cursiv::CoreServicesFor<ElixirSharedCoreServices> {
  std::unique_ptr<const ElixirValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ElixirCoreServices& services);

}  // namespace elixir
