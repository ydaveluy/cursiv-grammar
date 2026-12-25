// The services of the nasm language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "nasm/validation/NasmValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace nasm {

struct NasmSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct NasmCoreServices : cursiv::CoreServicesFor<NasmSharedCoreServices> {
  std::unique_ptr<const NasmValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(NasmCoreServices& services);

}  // namespace nasm
