// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "evmbytecode/CoreServices.hpp"

namespace evmbytecode {

struct EvmBytecodeSharedServices : EvmBytecodeSharedCoreServices,
                                   cursiv::SharedLspServices {};

struct EvmBytecodeServices final
    : cursiv::LspServicesFor<EvmBytecodeCoreServices,
                             EvmBytecodeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace evmbytecode
