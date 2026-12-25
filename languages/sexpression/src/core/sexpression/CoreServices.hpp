// The services of the sexpression language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "sexpression/validation/SexpressionValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace sexpression {

struct SexpressionSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SexpressionCoreServices
    : cursiv::CoreServicesFor<SexpressionSharedCoreServices> {
  std::unique_ptr<const SexpressionValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SexpressionCoreServices& services);

}  // namespace sexpression
