// The services of the xquery language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "xquery/validation/XQueryValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace xquery {

struct XQuerySharedCoreServices : virtual cursiv::SharedCoreServices {};

struct XQueryCoreServices : cursiv::CoreServicesFor<XQuerySharedCoreServices> {
  std::unique_ptr<const XQueryValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(XQueryCoreServices& services);

}  // namespace xquery
