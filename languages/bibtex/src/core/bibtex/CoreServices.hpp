// The services of the bibtex language.
#pragma once

#include <memory>

#include "bibtex/validation/BibtexValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace bibtex {

struct BibtexSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct BibtexCoreServices : cursiv::CoreServicesFor<BibtexSharedCoreServices> {
  std::unique_ptr<const BibtexValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(BibtexCoreServices& services);

}  // namespace bibtex
