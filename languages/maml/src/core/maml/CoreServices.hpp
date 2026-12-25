// The services of the maml language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "maml/validation/MamlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace maml {

struct MamlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MamlCoreServices : cursiv::CoreServicesFor<MamlSharedCoreServices> {
  std::unique_ptr<const MamlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MamlCoreServices& services);

}  // namespace maml
