// The services of the lolcode language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "lolcode/validation/LolcodeValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace lolcode {

struct LolcodeSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LolcodeCoreServices
    : cursiv::CoreServicesFor<LolcodeSharedCoreServices> {
  std::unique_ptr<const LolcodeValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LolcodeCoreServices& services);

}  // namespace lolcode
