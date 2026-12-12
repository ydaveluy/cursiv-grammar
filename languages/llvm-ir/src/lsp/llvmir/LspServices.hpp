// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "llvmir/CoreServices.hpp"

namespace llvmir {

struct LlvmIrSharedServices : LlvmIrSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LlvmIrServices final
    : cursiv::LspServicesFor<LlvmIrCoreServices, LlvmIrSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace llvmir
