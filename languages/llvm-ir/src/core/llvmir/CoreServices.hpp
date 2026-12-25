// The services of the llvmir language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "llvmir/validation/LlvmIrValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace llvmir {

struct LlvmIrSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LlvmIrCoreServices : cursiv::CoreServicesFor<LlvmIrSharedCoreServices> {
  std::unique_ptr<const LlvmIrValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LlvmIrCoreServices& services);

}  // namespace llvmir
