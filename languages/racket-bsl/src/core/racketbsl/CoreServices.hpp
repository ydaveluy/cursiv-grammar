// The services of the racketbsl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "racketbsl/validation/RacketBslValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace racketbsl {

struct RacketBslSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RacketBslCoreServices
    : cursiv::CoreServicesFor<RacketBslSharedCoreServices> {
  std::unique_ptr<const RacketBslValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RacketBslCoreServices& services);

}  // namespace racketbsl
