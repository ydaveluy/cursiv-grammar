// The services of the newick language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "newick/validation/NewickValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace newick {

struct NewickSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct NewickCoreServices : cursiv::CoreServicesFor<NewickSharedCoreServices> {
  std::unique_ptr<const NewickValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(NewickCoreServices& services);

}  // namespace newick
