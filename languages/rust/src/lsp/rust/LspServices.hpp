// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "rust/CoreServices.hpp"

namespace rust {

struct RustSharedServices : RustSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RustServices final
    : cursiv::LspServicesFor<RustCoreServices, RustSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace rust
