// The services of the capnproto language.
#pragma once

#include <memory>

#include "capnproto/validation/CapnprotoValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace capnproto {

struct CapnprotoSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CapnprotoCoreServices
    : cursiv::CoreServicesFor<CapnprotoSharedCoreServices> {
  std::unique_ptr<const CapnprotoValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CapnprotoCoreServices& services);

}  // namespace capnproto
