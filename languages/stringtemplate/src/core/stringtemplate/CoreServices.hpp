// The services of the stringtemplate language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "stringtemplate/validation/StringtemplateValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace stringtemplate {

struct StringtemplateSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct StringtemplateCoreServices
    : cursiv::CoreServicesFor<StringtemplateSharedCoreServices> {
  std::unique_ptr<const StringtemplateValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(StringtemplateCoreServices& services);

}  // namespace stringtemplate
