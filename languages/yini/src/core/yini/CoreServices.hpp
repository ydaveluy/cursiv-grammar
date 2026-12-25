// The services of the yini language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "yini/validation/YiniValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace yini {

struct YiniSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct YiniCoreServices : cursiv::CoreServicesFor<YiniSharedCoreServices> {
  std::unique_ptr<const YiniValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(YiniCoreServices& services);

}  // namespace yini
