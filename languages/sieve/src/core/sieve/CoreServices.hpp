// The services of the sieve language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "sieve/validation/SieveValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace sieve {

struct SieveSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SieveCoreServices : cursiv::CoreServicesFor<SieveSharedCoreServices> {
  std::unique_ptr<const SieveValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SieveCoreServices& services);

}  // namespace sieve
