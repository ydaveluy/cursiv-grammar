// The services of the xpath language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "xpath/validation/XpathValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace xpath {

struct XpathSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct XpathCoreServices : cursiv::CoreServicesFor<XpathSharedCoreServices> {
  std::unique_ptr<const XpathValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(XpathCoreServices& services);

}  // namespace xpath
