// The services of the yara language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "yara/validation/YaraValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace yara {

struct YaraSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct YaraCoreServices : cursiv::CoreServicesFor<YaraSharedCoreServices> {
  std::unique_ptr<const YaraValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(YaraCoreServices& services);

}  // namespace yara
