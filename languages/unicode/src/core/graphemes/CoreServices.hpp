// The services of the graphemes language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "graphemes/validation/GraphemesValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace graphemes {

struct GraphemesSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct GraphemesCoreServices
    : cursiv::CoreServicesFor<GraphemesSharedCoreServices> {
  std::unique_ptr<const GraphemesValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(GraphemesCoreServices& services);

}  // namespace graphemes
