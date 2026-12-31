// The services of the langium language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "langium/references/LangiumImports.hpp"
#include "langium/validation/LangiumValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace langium {

struct LangiumSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LangiumCoreServices
    : cursiv::CoreServicesFor<LangiumSharedCoreServices> {
  std::unique_ptr<const LangiumImports> imports;
  std::unique_ptr<const LangiumValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LangiumCoreServices& services);

}  // namespace langium
