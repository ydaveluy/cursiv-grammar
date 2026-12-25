// The services of the erlang language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "erlang/validation/ErlangValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace erlang {

struct ErlangSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ErlangCoreServices : cursiv::CoreServicesFor<ErlangSharedCoreServices> {
  std::unique_ptr<const ErlangValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ErlangCoreServices& services);

}  // namespace erlang
