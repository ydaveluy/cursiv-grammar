// The services of the abnf language.
#pragma once

#include <memory>

#include "abnf/validation/AbnfValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace abnf {

struct AbnfSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct AbnfCoreServices : cursiv::CoreServicesFor<AbnfSharedCoreServices> {
  std::unique_ptr<const AbnfValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(AbnfCoreServices& services);

}  // namespace abnf
