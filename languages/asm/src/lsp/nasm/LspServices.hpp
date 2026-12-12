// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "nasm/CoreServices.hpp"

namespace nasm {

struct NasmSharedServices : NasmSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct NasmServices final
    : cursiv::LspServicesFor<NasmCoreServices, NasmSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace nasm
