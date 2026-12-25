// The services of the ebnf language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "ebnf/validation/EbnfValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace ebnf {

struct EbnfSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct EbnfCoreServices : cursiv::CoreServicesFor<EbnfSharedCoreServices> {
  std::unique_ptr<const EbnfValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(EbnfCoreServices& services);

}  // namespace ebnf
