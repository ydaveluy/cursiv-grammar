// The services of the racketisl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "racketisl/validation/RacketIslValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace racketisl {

struct RacketIslSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RacketIslCoreServices
    : cursiv::CoreServicesFor<RacketIslSharedCoreServices> {
  std::unique_ptr<const RacketIslValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RacketIslCoreServices& services);

}  // namespace racketisl
