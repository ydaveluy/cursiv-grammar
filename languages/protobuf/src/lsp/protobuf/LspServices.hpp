// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "protobuf/CoreServices.hpp"

namespace protobuf {

struct ProtobufSharedServices : ProtobufSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ProtobufServices final
    : cursiv::LspServicesFor<ProtobufCoreServices, ProtobufSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace protobuf
