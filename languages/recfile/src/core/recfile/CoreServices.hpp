// The services of the recfile language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "recfile/validation/RecfileValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace recfile {

struct RecfileSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RecfileCoreServices
    : cursiv::CoreServicesFor<RecfileSharedCoreServices> {
  std::unique_ptr<const RecfileValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RecfileCoreServices& services);

}  // namespace recfile
