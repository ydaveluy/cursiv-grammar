// The services of the flatbuffers language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "flatbuffers/references/FlatbuffersIncludes.hpp"
#include "flatbuffers/validation/FlatbuffersValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace flatbuffers {

struct FlatbuffersSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct FlatbuffersCoreServices
    : cursiv::CoreServicesFor<FlatbuffersSharedCoreServices> {
  std::unique_ptr<const FlatbuffersIncludes> includes;
  std::unique_ptr<const FlatbuffersValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(FlatbuffersCoreServices& services);

}  // namespace flatbuffers
