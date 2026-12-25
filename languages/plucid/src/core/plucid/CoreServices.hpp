// The services of the plucid language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "plucid/validation/PlucidValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace plucid {

struct PlucidSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PlucidCoreServices : cursiv::CoreServicesFor<PlucidSharedCoreServices> {
  std::unique_ptr<const PlucidValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PlucidCoreServices& services);

}  // namespace plucid
