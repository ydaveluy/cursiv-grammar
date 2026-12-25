// The services of the datalog language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "datalog/validation/DatalogValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace datalog {

struct DatalogSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct DatalogCoreServices
    : cursiv::CoreServicesFor<DatalogSharedCoreServices> {
  std::unique_ptr<const DatalogValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(DatalogCoreServices& services);

}  // namespace datalog
