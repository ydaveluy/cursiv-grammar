// The services of the pcre language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pcre/validation/PcreValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pcre {

struct PcreSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PcreCoreServices : cursiv::CoreServicesFor<PcreSharedCoreServices> {
  std::unique_ptr<const PcreValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PcreCoreServices& services);

}  // namespace pcre
