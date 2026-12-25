// The services of the tinyosnesc language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "tinyosnesc/validation/TinyosNescValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace tinyosnesc {

struct TinyosNescSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TinyosNescCoreServices
    : cursiv::CoreServicesFor<TinyosNescSharedCoreServices> {
  std::unique_ptr<const TinyosNescValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TinyosNescCoreServices& services);

}  // namespace tinyosnesc
