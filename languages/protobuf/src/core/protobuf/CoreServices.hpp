// The services of the protobuf language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "protobuf/ProtobufImports.hpp"
#include "protobuf/validation/ProtobufValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace protobuf {

struct ProtobufSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ProtobufCoreServices
    : cursiv::CoreServicesFor<ProtobufSharedCoreServices> {
  std::unique_ptr<const ProtobufImports> imports;
  std::unique_ptr<const ProtobufValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ProtobufCoreServices& services);

}  // namespace protobuf
