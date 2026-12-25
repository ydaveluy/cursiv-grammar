// The services of the csv language.
#pragma once

#include <memory>

#include "csv/validation/CsvValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace csv {

struct CsvSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CsvCoreServices : cursiv::CoreServicesFor<CsvSharedCoreServices> {
  std::unique_ptr<const CsvValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CsvCoreServices& services);

}  // namespace csv
