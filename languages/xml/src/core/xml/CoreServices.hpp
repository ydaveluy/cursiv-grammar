// The services of the xml language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "xml/validation/XmlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace xml {

struct XmlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct XmlCoreServices : cursiv::CoreServicesFor<XmlSharedCoreServices> {
  std::unique_ptr<const XmlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(XmlCoreServices& services);

}  // namespace xml
