// The services of the bdf language.
#pragma once

#include <memory>

#include "bdf/validation/BdfValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace bdf {

struct BdfSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct BdfCoreServices : cursiv::CoreServicesFor<BdfSharedCoreServices> {
  std::unique_ptr<const BdfValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(BdfCoreServices& services);

}  // namespace bdf
