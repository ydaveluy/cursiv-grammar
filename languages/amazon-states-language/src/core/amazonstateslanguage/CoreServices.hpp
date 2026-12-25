// The services of the amazonstateslanguage language.
#pragma once

#include <memory>

#include "amazonstateslanguage/validation/AmazonStatesLanguageValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace amazonstateslanguage {

struct AmazonStatesLanguageSharedCoreServices
    : virtual cursiv::SharedCoreServices {};

struct AmazonStatesLanguageCoreServices
    : cursiv::CoreServicesFor<AmazonStatesLanguageSharedCoreServices> {
  std::unique_ptr<const AmazonStatesLanguageValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AmazonStatesLanguageCoreServices& services);

}  // namespace amazonstateslanguage
