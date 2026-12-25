// The services of the sparql language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "sparql/validation/SparqlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace sparql {

struct SparqlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SparqlCoreServices : cursiv::CoreServicesFor<SparqlSharedCoreServices> {
  std::unique_ptr<const SparqlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SparqlCoreServices& services);

}  // namespace sparql
