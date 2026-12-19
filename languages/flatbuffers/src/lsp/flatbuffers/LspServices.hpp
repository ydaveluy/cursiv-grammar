// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "flatbuffers/CoreServices.hpp"

namespace flatbuffers {

struct FlatbuffersSharedServices : FlatbuffersSharedCoreServices,
                                   cursiv::SharedLspServices {};

struct FlatbuffersServices final
    : cursiv::LspServicesFor<FlatbuffersCoreServices,
                             FlatbuffersSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace flatbuffers
