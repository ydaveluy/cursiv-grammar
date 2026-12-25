// The services of the sgf language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "sgf/validation/SgfValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace sgf {

struct SgfSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SgfCoreServices : cursiv::CoreServicesFor<SgfSharedCoreServices> {
  std::unique_ptr<const SgfValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SgfCoreServices& services);

}  // namespace sgf
