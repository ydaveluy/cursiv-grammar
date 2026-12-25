// The services of the tcpheader language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "tcpheader/validation/TcpheaderValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace tcpheader {

struct TcpheaderSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TcpheaderCoreServices
    : cursiv::CoreServicesFor<TcpheaderSharedCoreServices> {
  std::unique_ptr<const TcpheaderValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TcpheaderCoreServices& services);

}  // namespace tcpheader
