// The services of the quakemap language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "quakemap/validation/QuakemapValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace quakemap {

struct QuakemapSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct QuakemapCoreServices
    : cursiv::CoreServicesFor<QuakemapSharedCoreServices> {
  std::unique_ptr<const QuakemapValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(QuakemapCoreServices& services);

}  // namespace quakemap
