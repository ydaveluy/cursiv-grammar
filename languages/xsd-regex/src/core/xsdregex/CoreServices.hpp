// The services of the xsdregex language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "xsdregex/validation/XsdRegexValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace xsdregex {

struct XsdRegexSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct XsdRegexCoreServices
    : cursiv::CoreServicesFor<XsdRegexSharedCoreServices> {
  std::unique_ptr<const XsdRegexValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(XsdRegexCoreServices& services);

}  // namespace xsdregex
