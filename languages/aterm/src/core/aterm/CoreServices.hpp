// The services of the aterm language.
#pragma once

#include <memory>

#include "aterm/validation/AtermValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace aterm {

struct AtermSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AtermCoreServices : cursiv::CoreServicesFor<AtermSharedCoreServices> {
  std::unique_ptr<const AtermValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AtermCoreServices& services);

}  // namespace aterm
