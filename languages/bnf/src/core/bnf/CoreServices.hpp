// The services of the bnf language.
#pragma once

#include <memory>

#include "bnf/validation/BnfValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace bnf {

struct BnfSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct BnfCoreServices : cursiv::CoreServicesFor<BnfSharedCoreServices> {
  std::unique_ptr<const BnfValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(BnfCoreServices& services);

}  // namespace bnf
