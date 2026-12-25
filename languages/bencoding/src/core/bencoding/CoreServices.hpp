// The services of the bencoding language.
#pragma once

#include <memory>

#include "bencoding/validation/BencodingValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace bencoding {

struct BencodingSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct BencodingCoreServices
    : cursiv::CoreServicesFor<BencodingSharedCoreServices> {
  std::unique_ptr<const BencodingValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(BencodingCoreServices& services);

}  // namespace bencoding
