// The services of the mckeemanform language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "mckeemanform/validation/MckeemanFormValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace mckeemanform {

struct MckeemanFormSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MckeemanFormCoreServices
    : cursiv::CoreServicesFor<MckeemanFormSharedCoreServices> {
  std::unique_ptr<const MckeemanFormValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MckeemanFormCoreServices& services);

}  // namespace mckeemanform
