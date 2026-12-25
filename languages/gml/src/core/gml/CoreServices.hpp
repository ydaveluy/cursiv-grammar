// The services of the gml language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "gml/validation/GmlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace gml {

struct GmlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct GmlCoreServices : cursiv::CoreServicesFor<GmlSharedCoreServices> {
  std::unique_ptr<const GmlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(GmlCoreServices& services);

}  // namespace gml
