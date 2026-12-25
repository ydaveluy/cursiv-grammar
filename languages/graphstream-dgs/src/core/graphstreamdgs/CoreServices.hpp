// The services of the graphstreamdgs language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "graphstreamdgs/validation/GraphstreamDgsValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace graphstreamdgs {

struct GraphstreamDgsSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct GraphstreamDgsCoreServices
    : cursiv::CoreServicesFor<GraphstreamDgsSharedCoreServices> {
  std::unique_ptr<const GraphstreamDgsValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(GraphstreamDgsCoreServices& services);

}  // namespace graphstreamdgs
