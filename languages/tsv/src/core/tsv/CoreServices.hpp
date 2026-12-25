// The services of the tsv language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "tsv/validation/TsvValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace tsv {

struct TsvSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TsvCoreServices : cursiv::CoreServicesFor<TsvSharedCoreServices> {
  std::unique_ptr<const TsvValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TsvCoreServices& services);

}  // namespace tsv
