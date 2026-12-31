// The services of the thrift language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "thrift/validation/ThriftValidator.hpp"
#include "thrift/workspace/ThriftIndexManager.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace thrift {

struct ThriftSharedCoreServices : virtual cursiv::SharedCoreServices {
  ThriftSharedCoreServices() {
    indexManager = std::make_unique<ThriftIndexManager>(*this);
  }
};

struct ThriftCoreServices : cursiv::CoreServicesFor<ThriftSharedCoreServices> {
  std::unique_ptr<const ThriftValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ThriftCoreServices& services);

}  // namespace thrift
