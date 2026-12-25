// The services of the spass language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "spass/validation/SpassValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace spass {

struct SpassSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SpassCoreServices : cursiv::CoreServicesFor<SpassSharedCoreServices> {
  std::unique_ptr<const SpassValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SpassCoreServices& services);

}  // namespace spass
