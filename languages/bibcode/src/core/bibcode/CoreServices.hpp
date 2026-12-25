// The services of the bibcode language.
#pragma once

#include <memory>

#include "bibcode/validation/BibcodeValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace bibcode {

struct BibcodeSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct BibcodeCoreServices
    : cursiv::CoreServicesFor<BibcodeSharedCoreServices> {
  std::unique_ptr<const BibcodeValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(BibcodeCoreServices& services);

}  // namespace bibcode
