// The services of the asn language.
#pragma once

#include <memory>

#include "asn/validation/AsnValidator.hpp"
#include "asn/workspace/AsnIndexManager.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace asn {

struct AsnSharedCoreServices : virtual cursiv::SharedCoreServices {
  AsnSharedCoreServices() {
    indexManager = std::make_unique<AsnIndexManager>(*this);
  }
};

struct AsnCoreServices : cursiv::CoreServicesFor<AsnSharedCoreServices> {
  std::unique_ptr<const AsnValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AsnCoreServices& services);

}  // namespace asn
